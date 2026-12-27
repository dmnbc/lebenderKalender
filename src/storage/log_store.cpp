#include "storage/log_store.h"

#include "logging/log_export.h"
#include "storage/mapper.h"

namespace lk::storage {

LogStore::LogStore(Storage &storage)
    : m_storage(storage)
{
}

QList<BufferLog> LogStore::bufferLogs(bool *ok)
{
    m_lastError.clear();
    const QList<QVariantMap> records = m_storage.list(Table::Pufferprotokoll, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    QList<BufferLog> result;
    for (const QVariantMap &record : records) {
        result.append(bufferLogFromRecord(record));
    }
    return result;
}

QList<EventLog> LogStore::eventLogs(bool *ok)
{
    m_lastError.clear();
    const QList<QVariantMap> records = m_storage.list(Table::Ereignisprotokoll, ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
        return {};
    }
    QList<EventLog> result;
    for (const QVariantMap &record : records) {
        result.append(eventLogFromRecord(record));
    }
    return result;
}

Id LogStore::recordEvent(const EventLog &event, bool *ok)
{
    m_lastError.clear();
    const Id id = m_storage.insert(Table::Ereignisprotokoll, toRecord(event), ok);
    if (ok != nullptr && !*ok) {
        m_lastError = m_storage.lastError();
    }
    return id;
}

bool LogStore::exportText(const QString &filePath, QString *errorMessage)
{
    bool ok = false;
    const QList<BufferLog> buffers = bufferLogs(&ok);
    if (!ok) {
        if (errorMessage != nullptr) {
            *errorMessage = lastError();
        }
        return false;
    }
    const QList<EventLog> events = eventLogs(&ok);
    if (!ok) {
        if (errorMessage != nullptr) {
            *errorMessage = lastError();
        }
        return false;
    }
    return logging::writeLogText(filePath, buffers, events, errorMessage);
}

QString LogStore::lastError() const
{
    return m_lastError.isEmpty() ? m_storage.lastError() : m_lastError;
}

}
