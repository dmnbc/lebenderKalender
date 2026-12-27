#include "storage/project_store.h"

#include "storage/calendar_store.h"
#include "storage/mapper.h"

namespace lk::storage {

ProjectStore::ProjectStore(Storage &storage)
    : m_storage(storage)
{
}

QList<Project> ProjectStore::projects(bool *ok)
{
    m_lastError.clear();
    const QList<QVariantMap> records = m_storage.list(Table::Projekt, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    QList<Project> result;
    for (const QVariantMap &record : records) {
        result.append(projectFromRecord(record));
    }
    return result;
}

std::optional<Project> ProjectStore::project(Id id, bool *ok)
{
    m_lastError.clear();
    const auto record = m_storage.get(Table::Projekt, id, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return std::nullopt;
    }
    if (!record.has_value()) {
        return std::nullopt;
    }
    return projectFromRecord(*record);
}

Id ProjectStore::createProject(const Project &project, bool *ok)
{
    m_lastError.clear();
    const int id = m_storage.insert(Table::Projekt, toRecord(project), ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
    }
    return id;
}

bool ProjectStore::updateProject(const Project &project, bool *ok)
{
    m_lastError.clear();
    const bool result = m_storage.update(Table::Projekt, project.id, toRecord(project), ok);
    if (!result) {
        m_lastError = m_storage.lastError();
    }
    return result;
}

bool ProjectStore::changeStatus(Id projectId, ProjectStatus target, const QDateTime &now, Project &updated)
{
    m_lastError.clear();
    bool ok = false;
    const auto current = project(projectId, &ok);
    if (!ok) {
        return false;
    }
    if (!current.has_value()) {
        return fail(QStringLiteral("Das Projekt wurde nicht gefunden."));
    }
    if (!canTransition(current->status, target)) {
        return fail(QStringLiteral("Der Statuswechsel von '%1' nach '%2' ist nicht zulässig.")
                        .arg(toString(current->status), toString(target)));
    }

    QList<Id> blocksToDelete;
    if (target == ProjectStatus::VorzeitigBeendet || target == ProjectStatus::Abgebrochen) {
        const QList<Block> blocks = CalendarStore(m_storage).blocks(&ok);
        if (!ok) {
            m_lastError = m_storage.lastError();
            return false;
        }
        blocksToDelete = futureFixedBlockIds(blocks, projectId, now);
    }

    Project changed = *current;
    changed.status = target;
    if (!m_storage.beginTransaction(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        return false;
    }
    if (!m_storage.update(Table::Projekt, projectId, toRecord(changed), &ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    for (Id blockId : blocksToDelete) {
        if (!m_storage.remove(Table::Block, blockId, &ok) || !ok) {
            m_lastError = m_storage.lastError();
            m_storage.rollback();
            return false;
        }
    }

    EventLog log;
    log.timestamp = now;
    log.source = QStringLiteral("Projekt");
    log.event = QStringLiteral("Statusänderung");
    log.detail = QStringLiteral("Projekt %1: %2 -> %3; %4 zukünftige Blöcke freigegeben")
                     .arg(projectId)
                     .arg(toString(current->status), toString(target))
                     .arg(blocksToDelete.size());
    if (m_storage.insert(Table::Ereignisprotokoll, toRecord(log), &ok) <= 0 || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    updated = changed;
    return true;
}

QString ProjectStore::lastError() const
{
    return m_lastError.isEmpty() ? m_storage.lastError() : m_lastError;
}

bool ProjectStore::fail(const QString &message)
{
    m_lastError = message;
    return false;
}

}
