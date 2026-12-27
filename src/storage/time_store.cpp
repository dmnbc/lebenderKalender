#include "storage/time_store.h"

#include "storage/calendar_store.h"
#include "storage/mapper.h"

using namespace lk::planning;

namespace lk::storage {

TimeStore::TimeStore(Storage &storage)
    : m_storage(storage)
{
}

bool TimeStore::startTimer(Id activityId, const QDateTime &begin, TimeEntry &created)
{
    m_lastError.clear();
    if (activityId <= 0 || !begin.isValid()) {
        return fail(QStringLiteral("Für den Timer werden eine gültige Tätigkeit und ein gültiger Beginn benötigt."));
    }
    bool ok = false;
    const auto active = activeTimer(&ok);
    if (!ok) {
        return false;
    }
    if (active.has_value()) {
        return fail(QStringLiteral("Es läuft bereits ein Timer. Stoppen Sie ihn vor dem Start eines neuen Timers."));
    }

    TimeEntry entry = makeTimerEntry(activityId, begin);
    const int id = m_storage.insert(Table::Zeiterfassung, toRecord(entry), &ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    entry.id = id;
    created = entry;
    return true;
}

bool TimeStore::stopActiveTimer(const QDateTime &end, TimeEntry &stopped)
{
    m_lastError.clear();
    bool ok = false;
    auto active = activeTimer(&ok);
    if (!ok) {
        return false;
    }
    if (!active.has_value()) {
        return fail(QStringLiteral("Es ist kein Timer aktiv, der gestoppt werden könnte."));
    }

    TimeEntry entry = *active;
    QString validationError;
    if (!stopTimerEntry(entry, end, &validationError)) {
        return fail(validationError);
    }
    if (!m_storage.beginTransaction(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    if (!m_storage.update(Table::Zeiterfassung, entry.id, toRecord(entry), &ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    if (!recordEvent(QStringLiteral("E2"), entry.activityId, end)) {
        m_storage.rollback();
        return false;
    }
    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    stopped = entry;
    return true;
}

bool TimeStore::addManualEntry(Id activityId, const QDateTime &begin, const QDateTime &end, Id &createdId)
{
    m_lastError.clear();
    const auto entry = makeManualEntry(activityId, begin, end);
    if (!entry.has_value()) {
        return fail(QStringLiteral("Die manuelle Erfassung benötigt eine Tätigkeit und ein Ende nach dem Beginn."));
    }

    bool ok = false;
    if (!m_storage.beginTransaction(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    const int id = m_storage.insert(Table::Zeiterfassung, toRecord(*entry), &ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    if (!recordEvent(QStringLiteral("E3"), activityId, end)) {
        m_storage.rollback();
        return false;
    }
    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    createdId = id;
    return true;
}

bool TimeStore::addCalendarBlock(const Block &block, Id &createdEntryId)
{
    m_lastError.clear();
    if (block.activityId <= 0 || !block.begin.isValid() || !block.end.isValid() || block.end <= block.begin) {
        return fail(QStringLiteral("Der Kalenderblock benötigt eine Tätigkeit und ein Ende nach dem Beginn."));
    }

    TimeEntry entry = makeCalendarEntry(block);
    Block storedBlock = block;
    storedBlock.type = BlockType::Erfasst;
    storedBlock.fixed = true;

    bool ok = false;
    const CalendarInput input = CalendarStore(m_storage).calendarInput(&ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    if (!findConflicts(storedBlock, input).isEmpty()) {
        return fail(QStringLiteral("Der Kalenderblock überschneidet sich mit einem fixierten Block oder einer Abwesenheit."));
    }
    if (!m_storage.beginTransaction(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    const int entryId = m_storage.insert(Table::Zeiterfassung, toRecord(entry), &ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    if (!m_storage.insert(Table::Block, toRecord(storedBlock), &ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    createdEntryId = entryId;
    return true;
}

std::optional<TimeEntry> TimeStore::activeTimer(bool *ok)
{
    const QList<TimeEntry> allEntries = entries(ok);
    if (ok != nullptr && !*ok) {
        return std::nullopt;
    }
    return findActiveTimer(allEntries);
}

QList<TimeEntry> TimeStore::entries(bool *ok)
{
    m_lastError.clear();
    const QList<QVariantMap> records = m_storage.list(Table::Zeiterfassung, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    QList<TimeEntry> result;
    for (const QVariantMap &record : records) {
        result.append(timeEntryFromRecord(record));
    }
    return result;
}

QString TimeStore::lastError() const
{
    return m_lastError.isEmpty() ? m_storage.lastError() : m_lastError;
}

bool TimeStore::recordEvent(const QString &event, Id activityId, const QDateTime &timestamp)
{
    EventLog log;
    log.timestamp = timestamp;
    log.source = QStringLiteral("Zeiterfassung");
    log.event = event;
    log.detail = QStringLiteral("Tätigkeit %1").arg(activityId);
    bool ok = false;
    const int id = m_storage.insert(Table::Ereignisprotokoll, toRecord(log), &ok);
    if (!ok || id <= 0) {
        m_lastError = m_storage.lastError();
        return false;
    }
    return true;
}

bool TimeStore::fail(const QString &message)
{
    m_lastError = message;
    return false;
}

}
