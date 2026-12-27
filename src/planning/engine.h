#pragma once

#include "planning/candidates.h"

#include <optional>

namespace lk::planning {

struct PlanningRequest {
    Id projectId = 0;
    Id activityId = 0;
    double durationHours = 0.0;
    QDate latestEnd;
    std::optional<QDateTime> start;
    int minimumBlockMinutes = 60;
    double bufferWarningThresholdHours = 0.0;
    int horizonDays = 3660;
};

struct PlanningResult {
    QList<Block> blocks;
    std::optional<QDateTime> calculatedStart;
    std::optional<QDateTime> calculatedEnd;
    double bufferHours = 0.0;
    bool deadlineFeasible = false;
    bool bufferWarningNeeded = false;
    QString message;

    qint64 plannedMinutes() const;
};

PlanningResult planBackward(const PlanningRequest &request, const CalendarInput &calendar);
PlanningResult planForward(const PlanningRequest &request, const CalendarInput &calendar);
double calculateBuffer(const QDate &latestEnd, const QDateTime &calculatedEnd);
QDate suggestNewDeadline(const PlanningRequest &request, const CalendarInput &calendar, const QDate &from);

}
