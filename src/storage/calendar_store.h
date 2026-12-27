#pragma once

#include "planning/schedule.h"
#include "storage/storage.h"

namespace lk::storage {

class CalendarStore
{
public:
    explicit CalendarStore(Storage &storage);

    planning::CalendarInput calendarInput(bool *ok = nullptr);
    QList<Block> blocks(bool *ok = nullptr);
    bool insertBlock(const Block &candidate, Id &createdId);
    bool insertSeries(const Block &templateBlock, const planning::SeriesRule &rule, QList<Id> &createdIds);
    QString lastError() const;

private:
    bool fail(const QString &message);

    Storage &m_storage;
    QString m_lastError;
};

}
