#pragma once

#include "core/types.h"

namespace lk {

struct TimeComparison {
    Id activityId = 0;
    QString activityName;
    double plannedHours = 0.0;
    double actualHours = 0.0;
    double differenceHours = 0.0;
};

TimeEntry makeTimerEntry(Id activityId, const QDateTime &begin);
std::optional<TimeEntry> makeManualEntry(Id activityId, const QDateTime &begin, const QDateTime &end);
TimeEntry makeCalendarEntry(const Block &block);
bool stopTimerEntry(TimeEntry &entry, const QDateTime &end, QString *errorMessage = nullptr);
std::optional<TimeEntry> findActiveTimer(const QList<TimeEntry> &entries);
double recordedHours(const QList<TimeEntry> &entries, Id activityId, const QDateTime &now);
QList<TimeComparison> comparePlannedActual(const QList<Activity> &activities, const QList<TimeEntry> &entries,
                                           const QDateTime &now);

}
