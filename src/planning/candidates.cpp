#include "planning/candidates.h"

#include <algorithm>

namespace lk::planning {
namespace {

bool intervalOrder(const TimeInterval &left, const TimeInterval &right)
{
    if (left.begin == right.begin) {
        return left.end < right.end;
    }
    return left.begin < right.begin;
}

void removeInvalid(QList<TimeInterval> &intervals)
{
    intervals.erase(std::remove_if(intervals.begin(), intervals.end(), [](const TimeInterval &interval) {
        return !interval.isValid();
    }), intervals.end());
}

}

qint64 TimeInterval::durationMinutes() const
{
    if (!isValid()) {
        return 0;
    }
    return begin.secsTo(end) / 60;
}

bool TimeInterval::isValid() const
{
    return begin.isValid() && end.isValid() && begin < end;
}

QList<TimeInterval> candidateTimesForDay(const QDate &day, const CalendarInput &calendar)
{
    if (!day.isValid()) {
        return {};
    }

    QList<TimeInterval> candidates;
    for (const WorkingTimeWindow &window : calendar.workingTimes) {
        if (window.weekday != day.dayOfWeek() || !window.begin.isValid() || !window.end.isValid()
            || window.begin >= window.end) {
            continue;
        }
        candidates.append({QDateTime(day, window.begin), QDateTime(day, window.end)});
    }
    candidates = mergeIntervals(candidates);

    QList<TimeInterval> blockers;
    for (const Block &block : calendar.fixedBlocks) {
        if (block.fixed && block.begin.isValid() && block.end.isValid() && block.begin < block.end) {
            blockers.append({block.begin, block.end});
        }
    }
    for (const Absence &absence : calendar.absences) {
        if (absence.from.isValid() && absence.to.isValid() && absence.from < absence.to) {
            blockers.append({absence.from, absence.to});
        }
    }

    for (const TimeInterval &blocker : blockers) {
        QList<TimeInterval> reduced;
        for (const TimeInterval &candidate : candidates) {
            reduced.append(subtractInterval(candidate, blocker));
        }
        candidates = mergeIntervals(reduced);
    }
    removeInvalid(candidates);
    return candidates;
}

QList<TimeInterval> subtractInterval(const TimeInterval &interval, const TimeInterval &blocker)
{
    if (!interval.isValid()) {
        return {};
    }
    if (!blocker.isValid() || !overlaps(interval, blocker)) {
        return {interval};
    }

    QList<TimeInterval> result;
    if (blocker.begin > interval.begin) {
        result.append({interval.begin, std::min(blocker.begin, interval.end)});
    }
    if (blocker.end < interval.end) {
        result.append({std::max(blocker.end, interval.begin), interval.end});
    }
    removeInvalid(result);
    return result;
}

QList<TimeInterval> mergeIntervals(QList<TimeInterval> intervals)
{
    removeInvalid(intervals);
    std::sort(intervals.begin(), intervals.end(), intervalOrder);
    if (intervals.isEmpty()) {
        return {};
    }

    QList<TimeInterval> merged;
    TimeInterval current = intervals.first();
    for (qsizetype index = 1; index < intervals.size(); ++index) {
        const TimeInterval &next = intervals.at(index);
        if (next.begin <= current.end) {
            current.end = std::max(current.end, next.end);
        } else {
            merged.append(current);
            current = next;
        }
    }
    merged.append(current);
    return merged;
}

bool overlaps(const TimeInterval &left, const TimeInterval &right)
{
    return left.isValid() && right.isValid() && left.begin < right.end && right.begin < left.end;
}

}
