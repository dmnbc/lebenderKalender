#include "storage/calendar_store.h"

#include "core/timekeeping.h"
#include "storage/mapper.h"

#include <QHash>

#include <algorithm>

using namespace lk::planning;

namespace lk::storage {

CalendarStore::CalendarStore(Storage &storage)
    : m_storage(storage)
{
}

CalendarInput CalendarStore::calendarInput(bool *ok)
{
    m_lastError.clear();
    CalendarInput input;
    input.fixedBlocks = blocks(ok);
    if (ok != nullptr && !*ok) {
        return input;
    }
    const QList<QVariantMap> absenceRecords = m_storage.list(Table::Abwesenheit, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return input;
    }
    for (const QVariantMap &record : absenceRecords) {
        input.absences.append(absenceFromRecord(record));
    }
    return input;
}

QList<Block> CalendarStore::blocks(bool *ok)
{
    m_lastError.clear();
    const QList<QVariantMap> blockRecords = m_storage.list(Table::Block, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    const QList<QVariantMap> activityRecords = m_storage.list(Table::Taetigkeit, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    const QList<QVariantMap> projectRecords = m_storage.list(Table::Projekt, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }

    const QList<QVariantMap> entryRecords = m_storage.list(Table::Zeiterfassung, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    const QList<QVariantMap> bufferRecords = m_storage.list(Table::Pufferprotokoll, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }

    QHash<Id, Activity> activities;
    for (const QVariantMap &record : activityRecords) {
        const Activity activity = activityFromRecord(record);
        activities.insert(activity.id, activity);
    }
    QHash<Id, Project> projects;
    for (const QVariantMap &record : projectRecords) {
        const Project project = projectFromRecord(record);
        projects.insert(project.id, project);
    }
    QList<TimeEntry> entries;
    for (const QVariantMap &record : entryRecords) {
        entries.append(timeEntryFromRecord(record));
    }

    const QDateTime now = QDateTime::currentDateTime();
    QHash<Id, double> remainingByActivity;
    for (auto iterator = activities.constBegin(); iterator != activities.constEnd(); ++iterator) {
        const Activity &activity = iterator.value();
        remainingByActivity.insert(activity.id,
                                   std::max(0.0, activity.plannedHours - recordedHours(entries, activity.id, now)));
    }
    QHash<Id, BufferLog> latestBufferByProject;
    for (const QVariantMap &record : bufferRecords) {
        const BufferLog buffer = bufferLogFromRecord(record);
        if (!latestBufferByProject.contains(buffer.projectId)
            || buffer.timestamp > latestBufferByProject.value(buffer.projectId).timestamp) {
            latestBufferByProject.insert(buffer.projectId, buffer);
        }
    }

    QList<Block> result;
    for (const QVariantMap &record : blockRecords) {
        Block block = blockFromRecord(record);
        const Activity activity = activities.value(block.activityId);
        const Project project = projects.value(activity.projectId);
        block.projectId = activity.projectId;
        block.activityName = activity.name;
        block.projectName = project.name;
        block.remainingHours = remainingByActivity.value(activity.id);
        block.bufferHours = latestBufferByProject.value(project.id).bufferHours;
        result.append(block);
    }
    return result;
}

bool CalendarStore::insertBlock(const Block &candidate, Id &createdId)
{
    m_lastError.clear();
    if (candidate.activityId <= 0 || !candidate.begin.isValid() || !candidate.end.isValid()
        || candidate.end <= candidate.begin) {
        return fail(QStringLiteral("Der Kalenderblock benötigt eine Tätigkeit und ein Ende nach dem Beginn."));
    }
    bool ok = false;
    const CalendarInput input = calendarInput(&ok);
    if (!ok) {
        return false;
    }
    const QList<Conflict> conflicts = findConflicts(candidate, input);
    if (!conflicts.isEmpty()) {
        return fail(QStringLiteral("Der Termin überschneidet sich mit einem fixierten Block oder einer Abwesenheit (%1 bis %2).")
                        .arg(conflicts.first().interval.begin.toString(QStringLiteral("dd.MM.yyyy HH:mm")),
                             conflicts.first().interval.end.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
    }
    createdId = m_storage.insert(Table::Block, toRecord(candidate), &ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    return true;
}

bool CalendarStore::insertSeries(const Block &templateBlock, const SeriesRule &rule, QList<Id> &createdIds)
{
    m_lastError.clear();
    createdIds.clear();
    QString validationError;
    const QList<Block> occurrences = createSeries(templateBlock, rule, &validationError);
    if (occurrences.isEmpty()) {
        return fail(validationError);
    }

    bool ok = false;
    const CalendarInput input = calendarInput(&ok);
    if (!ok) {
        return false;
    }
    QList<Block> accepted = input.fixedBlocks;
    for (const Block &occurrence : occurrences) {
        CalendarInput check = input;
        check.fixedBlocks = accepted;
        if (!findConflicts(occurrence, check).isEmpty()) {
            return fail(QStringLiteral("Die Serie wurde nicht gespeichert, weil mindestens ein Termin eine Doppelbelegung erzeugt."));
        }
        accepted.append(occurrence);
    }

    if (!m_storage.beginTransaction(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    for (const Block &occurrence : occurrences) {
        const int id = m_storage.insert(Table::Block, toRecord(occurrence), &ok);
        if (!ok) {
            m_lastError = m_storage.lastError();
            m_storage.rollback();
            createdIds.clear();
            return false;
        }
        createdIds.append(id);
    }
    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        createdIds.clear();
        return false;
    }
    return true;
}

QString CalendarStore::lastError() const
{
    return m_lastError.isEmpty() ? m_storage.lastError() : m_lastError;
}

bool CalendarStore::fail(const QString &message)
{
    m_lastError = message;
    return false;
}

}
