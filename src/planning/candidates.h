#pragma once

#include "core/types.h"

namespace lk::planning {

struct TimeInterval {
    QDateTime begin;
    QDateTime end;

    qint64 durationMinutes() const;
    bool isValid() const;
};

struct CalendarInput {
    QList<WorkingTimeWindow> workingTimes;
    QList<Block> fixedBlocks;
    QList<Absence> absences;
};

QList<TimeInterval> candidateTimesForDay(const QDate &day, const CalendarInput &calendar);
QList<TimeInterval> subtractInterval(const TimeInterval &interval, const TimeInterval &blocker);
QList<TimeInterval> mergeIntervals(QList<TimeInterval> intervals);
bool overlaps(const TimeInterval &left, const TimeInterval &right);

}
