#pragma once

#include "core/timekeeping.h"
#include "storage/storage.h"

namespace lk::storage {

class TimeStore
{
public:
    explicit TimeStore(Storage &storage);

    bool startTimer(Id activityId, const QDateTime &begin, TimeEntry &created);
    bool stopActiveTimer(const QDateTime &end, TimeEntry &stopped);
    bool addManualEntry(Id activityId, const QDateTime &begin, const QDateTime &end, Id &createdId);
    bool addCalendarBlock(const Block &block, Id &createdEntryId);

    std::optional<TimeEntry> activeTimer(bool *ok = nullptr);
    QList<TimeEntry> entries(bool *ok = nullptr);
    QString lastError() const;

private:
    bool recordEvent(const QString &event, Id activityId, const QDateTime &timestamp);
    bool fail(const QString &message);

    Storage &m_storage;
    QString m_lastError;
};

}
