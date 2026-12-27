#include "planning/engine.h"

#include <algorithm>
#include <cmath>

namespace lk::planning {
namespace {

QDateTime deadlineTime(const QDate &date)
{
    return QDateTime(date, QTime(23, 59, 59));
}

std::optional<qint64> requestedMinutes(const PlanningRequest &request)
{
    if (!std::isfinite(request.durationHours) || request.durationHours <= 0.0
        || request.minimumBlockMinutes <= 0 || request.horizonDays <= 0) {
        return std::nullopt;
    }
    const double minutes = request.durationHours * 60.0;
    if (minutes > static_cast<double>(std::numeric_limits<qint64>::max())) {
        return std::nullopt;
    }
    const qint64 rounded = static_cast<qint64>(std::llround(minutes));
    if (rounded <= 0) {
        return std::nullopt;
    }
    return rounded;
}

Block makeBlock(const PlanningRequest &request, const QDateTime &begin, const QDateTime &end)
{
    Block block;
    block.projectId = request.projectId;
    block.activityId = request.activityId;
    block.begin = begin;
    block.end = end;
    block.type = BlockType::Geplant;
    block.fixed = false;
    return block;
}

void extractTimes(PlanningResult &result)
{
    if (result.blocks.isEmpty()) {
        result.calculatedStart.reset();
        result.calculatedEnd.reset();
        return;
    }
    result.calculatedStart = result.blocks.first().begin;
    result.calculatedEnd = result.blocks.last().end;
}

PlanningResult invalidRequest()
{
    PlanningResult result;
    result.message = QStringLiteral("Dauer, Mindestblockgröße und Planungshorizont müssen gültige positive Werte haben.");
    return result;
}

bool isWorkingDay(const QDate &day, const CalendarInput &calendar)
{
    return std::any_of(calendar.workingTimes.constBegin(), calendar.workingTimes.constEnd(),
                       [&day](const WorkingTimeWindow &window) {
                           return window.weekday == day.dayOfWeek() && window.begin.isValid()
                               && window.end.isValid() && window.begin < window.end;
                       });
}

}

qint64 PlanningResult::plannedMinutes() const
{
    qint64 minutes = 0;
    for (const Block &block : blocks) {
        minutes += block.durationMinutes();
    }
    return minutes;
}

PlanningResult planBackward(const PlanningRequest &request, const CalendarInput &calendar)
{
    const auto totalMinutes = requestedMinutes(request);
    if (!totalMinutes.has_value() || !request.latestEnd.isValid()) {
        return invalidRequest();
    }

    PlanningResult result;
    qint64 remaining = *totalMinutes;
    QDate day = request.latestEnd;
    for (int dayIndex = 0; dayIndex < request.horizonDays && remaining > 0; ++dayIndex) {
        QList<TimeInterval> intervals = candidateTimesForDay(day, calendar);
        for (auto iterator = intervals.constEnd(); iterator != intervals.constBegin() && remaining > 0;) {
            --iterator;
            const TimeInterval interval = *iterator;
            QDateTime availableEnd = interval.end;
            if (day == request.latestEnd) {
                availableEnd = std::min(availableEnd, deadlineTime(request.latestEnd));
            }
            if (availableEnd <= interval.begin) {
                continue;
            }
            const qint64 available = interval.begin.secsTo(availableEnd) / 60;
            if (available <= 0 || (remaining > available && available < request.minimumBlockMinutes)) {
                continue;
            }

            const qint64 used = std::min(remaining, available);
            QDateTime begin = interval.begin;
            if (remaining <= available) {
                begin = availableEnd.addSecs(-used * 60);
            }
            result.blocks.prepend(makeBlock(request, begin, availableEnd));
            remaining -= used;
        }
        day = day.addDays(-1);
    }

    if (remaining > 0) {
        result.blocks.clear();
        result.message = QStringLiteral("Der Endtermin ist nicht haltbar: Vor ihm steht nicht genügend freie Arbeitszeit zur Verfügung.");
        return result;
    }

    extractTimes(result);
    result.deadlineFeasible = true;
    result.bufferHours = calculateBuffer(request.latestEnd, *result.calculatedEnd);
    result.bufferWarningNeeded = result.bufferHours <= request.bufferWarningThresholdHours;
    return result;
}

PlanningResult planForward(const PlanningRequest &request, const CalendarInput &calendar)
{
    const auto totalMinutes = requestedMinutes(request);
    if (!totalMinutes.has_value() || !request.start.has_value() || !request.start->isValid()) {
        return invalidRequest();
    }

    PlanningResult result;
    qint64 remaining = *totalMinutes;
    QDate day = request.start->date();
    for (int dayIndex = 0; dayIndex < request.horizonDays && remaining > 0; ++dayIndex) {
        const QList<TimeInterval> intervals = candidateTimesForDay(day, calendar);
        for (const TimeInterval &interval : intervals) {
            QDateTime availableBegin = interval.begin;
            if (day == request.start->date()) {
                availableBegin = std::max(availableBegin, *request.start);
            }
            if (availableBegin >= interval.end) {
                continue;
            }
            const qint64 available = availableBegin.secsTo(interval.end) / 60;
            if (available <= 0 || (remaining > available && available < request.minimumBlockMinutes)) {
                continue;
            }

            const qint64 used = std::min(remaining, available);
            const QDateTime end = availableBegin.addSecs(used * 60);
            result.blocks.append(makeBlock(request, availableBegin, end));
            remaining -= used;
            if (remaining == 0) {
                break;
            }
        }
        day = day.addDays(1);
    }

    extractTimes(result);
    if (remaining > 0) {
        result.message = QStringLiteral("Im Planungshorizont steht nicht genügend freie Arbeitszeit zur Verfügung.");
        return result;
    }

    if (!request.latestEnd.isValid()) {
        result.deadlineFeasible = true;
        return result;
    }

    result.bufferHours = calculateBuffer(request.latestEnd, *result.calculatedEnd);
    result.deadlineFeasible = *result.calculatedEnd <= deadlineTime(request.latestEnd);
    result.bufferWarningNeeded = result.deadlineFeasible
        && result.bufferHours <= request.bufferWarningThresholdHours;
    if (!result.deadlineFeasible) {
        result.message = QStringLiteral("Der spätest zulässige Endtermin wurde überschritten.");
    }
    return result;
}

double calculateBuffer(const QDate &latestEnd, const QDateTime &calculatedEnd)
{
    if (!latestEnd.isValid() || !calculatedEnd.isValid()) {
        return 0.0;
    }
    const double hours = static_cast<double>(calculatedEnd.secsTo(deadlineTime(latestEnd))) / 3600.0;
    return std::round(hours * 4.0) / 4.0;
}

QDate suggestNewDeadline(const PlanningRequest &request, const CalendarInput &calendar, const QDate &from)
{
    if (!from.isValid()) {
        return {};
    }
    PlanningRequest forward = request;
    forward.start = QDateTime(from, QTime(0, 0));
    forward.latestEnd = QDate();
    PlanningResult result = planForward(forward, calendar);
    if (!result.calculatedEnd.has_value() || result.plannedMinutes() == 0) {
        return {};
    }

    QDate suggestion = result.calculatedEnd->date();
    int workingDaysAdded = 0;
    for (int guard = 0; guard < request.horizonDays && workingDaysAdded < 5; ++guard) {
        suggestion = suggestion.addDays(1);
        if (isWorkingDay(suggestion, calendar)) {
            ++workingDaysAdded;
        }
    }
    return workingDaysAdded == 5 ? suggestion : QDate();
}

}
