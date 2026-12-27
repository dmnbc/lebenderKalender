#include "core/timekeeping.h"

namespace lk {

TimeEntry makeTimerEntry(Id activityId, const QDateTime &begin)
{
    TimeEntry entry;
    entry.activityId = activityId;
    entry.type = TimeEntryType::Timer;
    entry.begin = begin;
    return entry;
}

std::optional<TimeEntry> makeManualEntry(Id activityId, const QDateTime &begin, const QDateTime &end)
{
    if (activityId <= 0 || !begin.isValid() || !end.isValid() || end <= begin) {
        return std::nullopt;
    }
    TimeEntry entry;
    entry.activityId = activityId;
    entry.type = TimeEntryType::Manuell;
    entry.begin = begin;
    entry.end = end;
    return entry;
}

TimeEntry makeCalendarEntry(const Block &block)
{
    TimeEntry entry;
    entry.activityId = block.activityId;
    entry.type = TimeEntryType::Kalenderblock;
    entry.begin = block.begin;
    entry.end = block.end;
    return entry;
}

bool stopTimerEntry(TimeEntry &entry, const QDateTime &end, QString *errorMessage)
{
    QString error;
    if (entry.type != TimeEntryType::Timer || entry.end.has_value()) {
        error = QStringLiteral("Es ist kein stopbarer Timer für diese Erfassung aktiv.");
    } else if (!entry.begin.isValid() || !end.isValid() || end < entry.begin) {
        error = QStringLiteral("Das Timer-Ende muss nach dem Timer-Beginn liegen.");
    }
    if (!error.isEmpty()) {
        if (errorMessage != nullptr) {
            *errorMessage = error;
        }
        return false;
    }
    entry.end = end;
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

std::optional<TimeEntry> findActiveTimer(const QList<TimeEntry> &entries)
{
    for (const TimeEntry &entry : entries) {
        if (entry.type == TimeEntryType::Timer && !entry.end.has_value()) {
            return entry;
        }
    }
    return std::nullopt;
}

double recordedHours(const QList<TimeEntry> &entries, Id activityId, const QDateTime &now)
{
    double seconds = 0.0;
    for (const TimeEntry &entry : entries) {
        if (activityId > 0 && entry.activityId != activityId) {
            continue;
        }
        QDateTime end = entry.end.value_or(now);
        if (!entry.end.has_value() && entry.type != TimeEntryType::Timer) {
            continue;
        }
        if (!entry.begin.isValid() || !end.isValid() || end <= entry.begin) {
            continue;
        }
        seconds += static_cast<double>(entry.begin.secsTo(end));
    }
    return seconds / 3600.0;
}

QList<TimeComparison> comparePlannedActual(const QList<Activity> &activities, const QList<TimeEntry> &entries,
                                           const QDateTime &now)
{
    QList<TimeComparison> comparisons;
    for (const Activity &activity : activities) {
        TimeComparison comparison;
        comparison.activityId = activity.id;
        comparison.activityName = activity.name;
        comparison.plannedHours = activity.plannedHours;
        comparison.actualHours = recordedHours(entries, activity.id, now);
        comparison.differenceHours = comparison.actualHours - comparison.plannedHours;
        comparisons.append(comparison);
    }
    return comparisons;
}

}
