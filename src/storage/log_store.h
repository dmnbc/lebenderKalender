#pragma once

#include "storage/storage.h"

namespace lk::storage {

class LogStore
{
public:
    explicit LogStore(Storage &storage);

    QList<BufferLog> bufferLogs(bool *ok = nullptr);
    QList<EventLog> eventLogs(bool *ok = nullptr);
    Id recordEvent(const EventLog &event, bool *ok = nullptr);
    bool exportText(const QString &filePath, QString *errorMessage = nullptr);
    QString lastError() const;

private:
    Storage &m_storage;
    QString m_lastError;
};

}
