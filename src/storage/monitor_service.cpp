#include "storage/monitor_service.h"

#include "core/timekeeping.h"
#include "planning/engine.h"
#include "storage/calendar_store.h"
#include "storage/mapper.h"
#include "storage/project_store.h"
#include "storage/time_store.h"

#include <QSet>

#include <algorithm>
#include <cmath>

using namespace lk::monitor;
using namespace lk::planning;

namespace lk::storage {
namespace {

double remainingHours(const Activity &activity, const QList<TimeEntry> &entries, const QDateTime &now)
{
    return activity.plannedHours - recordedHours(entries, activity.id, now);
}

}

MonitorService::MonitorService(Storage &storage, const AppConfig &config)
    : m_storage(storage), m_config(config)
{
}

bool MonitorService::processEvent(MonitorEvent event, const QDateTime &now,
                                  const std::optional<QDateTime> &plannedEnd,
                                  const std::optional<QDateTime> &actualEnd,
                                  RecalculationResult *result)
{
    m_lastError.clear();
    RecalculationResult localResult;
    if (result != nullptr) {
        *result = RecalculationResult{};
    }
    if (!recordEvent(toString(event), QStringLiteral("Überwachungsereignis"), now)) {
        return false;
    }

    std::optional<DelayMatch> match;
    if (plannedEnd.has_value() && actualEnd.has_value()) {
        const DelayAssessment assessment = assessDelay(*plannedEnd, *actualEnd);
        if (assessment.delayed) {
            match = DelayMatch{0, 0, assessment};
        }
    } else {
        match = detectDelay(now);
        if (!m_lastError.isEmpty()) {
            return false;
        }
    }

    if (!match.has_value()) {
        return true;
    }
    const QString detail = match->activityId > 0
        ? QStringLiteral("Projekt %1, Tätigkeit %2: %3 Minuten Verzug")
              .arg(match->projectId)
              .arg(match->activityId)
              .arg(match->assessment.minutesLate)
        : QStringLiteral("%1 Minuten Verzug").arg(match->assessment.minutesLate);
    if (!recordEvent(QStringLiteral("Verzug"), detail, now)) {
        return false;
    }
    return recalculateActiveProjects(now, result == nullptr ? localResult : *result);
}

bool MonitorService::recalculateActiveProjects(const QDateTime &now, RecalculationResult &result)
{
    m_lastError.clear();
    result = RecalculationResult{};
    if (!now.isValid()) {
        return fail(QStringLiteral("Für die Neuberechnung wird ein gültiger Zeitpunkt benötigt."));
    }

    bool ok = false;
    const QList<Project> projects = ProjectStore(m_storage).projects(&ok);
    if (!ok) {
        return fail(m_storage.lastError());
    }
    const QList<QVariantMap> activityRecords = m_storage.list(Table::Taetigkeit, &ok);
    if (!ok) {
        return fail(m_storage.lastError());
    }
    CalendarInput input = CalendarStore(m_storage).calendarInput(&ok);
    if (!ok) {
        return fail(m_storage.lastError());
    }
    const QList<TimeEntry> entries = TimeStore(m_storage).entries(&ok);
    if (!ok) {
        return fail(m_storage.lastError());
    }
    input.workingTimes = m_config.workingTimes();

    QList<Activity> activities;
    for (const QVariantMap &record : activityRecords) {
        activities.append(activityFromRecord(record));
    }
    QSet<Id> activeProjectIds;
    for (const Project &project : projects) {
        if (project.status == ProjectStatus::Aktiv) {
            activeProjectIds.insert(project.id);
        }
    }
    result.examinedProjects = activeProjectIds.size();

    QSet<Id> blocksToDelete;
    for (const Block &block : input.fixedBlocks) {
        const auto activity = std::find_if(activities.constBegin(), activities.constEnd(), [&block](const Activity &value) {
            return value.id == block.activityId;
        });
        if (activity != activities.constEnd() && activeProjectIds.contains(activity->projectId)
            && block.fixed && block.begin.isValid() && block.begin > now) {
            blocksToDelete.insert(block.id);
        }
    }
    result.removedBlocks = blocksToDelete.size();

    if (!m_storage.beginTransaction(&ok) || !ok) {
        return fail(m_storage.lastError());
    }
    for (Id blockId : blocksToDelete) {
        if (!m_storage.remove(Table::Block, blockId, &ok) || !ok) {
            m_lastError = m_storage.lastError();
            m_storage.rollback();
            return false;
        }
    }
    input.fixedBlocks.erase(std::remove_if(input.fixedBlocks.begin(), input.fixedBlocks.end(),
                                           [&blocksToDelete](const Block &block) {
                                               return blocksToDelete.contains(block.id);
                                           }),
                            input.fixedBlocks.end());

    QSet<Id> recalculatedProjects;
    for (const Project &project : projects) {
        if (!activeProjectIds.contains(project.id)) {
            continue;
        }
        for (const Activity &activity : activities) {
            if (activity.projectId != project.id) {
                continue;
            }
            const double remaining = remainingHours(activity, entries, now);
            if (remaining <= 0.0) {
                continue;
            }

            PlanningRequest request;
            request.projectId = project.id;
            request.activityId = activity.id;
            request.durationHours = remaining;
            request.latestEnd = project.latestEnd;
            request.start = now;
            request.minimumBlockMinutes = m_config.minimumBlockMinutes();
            request.bufferWarningThresholdHours = m_config.bufferWarningThreshold();
            const PlanningResult planned = planForward(request, input);
            const qint64 expectedMinutes = static_cast<qint64>(std::llround(remaining * 60.0));

            if (planned.calculatedEnd.has_value()) {
                BufferLog buffer;
                buffer.projectId = project.id;
                buffer.timestamp = now;
                buffer.durationHours = remaining;
                buffer.latestEnd = project.latestEnd;
                buffer.calculatedEnd = *planned.calculatedEnd;
                buffer.bufferHours = planned.bufferHours;
                if (m_storage.insert(Table::Pufferprotokoll, toRecord(buffer), &ok) <= 0 || !ok) {
                    m_lastError = m_storage.lastError();
                    m_storage.rollback();
                    return false;
                }
            }

            if (!planned.deadlineFeasible || planned.plannedMinutes() != expectedMinutes
                || !planned.calculatedEnd.has_value()) {
                const QString warning = QStringLiteral("Projekt %1, Tätigkeit %2: %3")
                                            .arg(project.id)
                                            .arg(activity.id)
                                            .arg(planned.message.isEmpty()
                                                     ? QStringLiteral("Die Restdauer konnte nicht vollständig verplant werden.")
                                                     : planned.message);
                result.warnings.append(warning);
                if (!recordEvent(QStringLiteral("Warnung"), warning, now)) {
                    m_storage.rollback();
                    return false;
                }
                continue;
            }

            for (Block block : planned.blocks) {
                block.fixed = true;
                const int id = m_storage.insert(Table::Block, toRecord(block), &ok);
                if (!ok) {
                    m_lastError = m_storage.lastError();
                    m_storage.rollback();
                    return false;
                }
                block.id = id;
                input.fixedBlocks.append(block);
                ++result.insertedBlocks;
            }
            recalculatedProjects.insert(project.id);
            if (planned.bufferWarningNeeded) {
                const QString warning = QStringLiteral("Projekt %1: Pufferwarnung bei %2 Stunden.")
                                            .arg(project.id)
                                            .arg(planned.bufferHours);
                result.warnings.append(warning);
                if (!recordEvent(QStringLiteral("Pufferwarnung"), warning, now)) {
                    m_storage.rollback();
                    return false;
                }
            }
            if (!recordEvent(QStringLiteral("Neuberechnung"),
                             QStringLiteral("Projekt %1, Tätigkeit %2: %3 Blöcke, Puffer %4 Stunden")
                                 .arg(project.id)
                                 .arg(activity.id)
                                 .arg(planned.blocks.size())
                                 .arg(planned.bufferHours),
                             now)) {
                m_storage.rollback();
                return false;
            }
        }
    }

    if (!m_storage.commit(&ok) || !ok) {
        m_lastError = m_storage.lastError();
        m_storage.rollback();
        return false;
    }
    result.recalculatedProjects = recalculatedProjects.size();
    return true;
}

QString MonitorService::lastError() const
{
    return m_lastError.isEmpty() ? m_storage.lastError() : m_lastError;
}

std::optional<MonitorService::DelayMatch> MonitorService::detectDelay(const QDateTime &now)
{
    bool ok = false;
    const QList<Project> projects = ProjectStore(m_storage).projects(&ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return std::nullopt;
    }
    const QList<QVariantMap> activityRecords = m_storage.list(Table::Taetigkeit, &ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return std::nullopt;
    }
    const CalendarInput input = CalendarStore(m_storage).calendarInput(&ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return std::nullopt;
    }
    const QList<TimeEntry> entries = TimeStore(m_storage).entries(&ok);
    if (!ok) {
        m_lastError = m_storage.lastError();
        return std::nullopt;
    }

    QSet<Id> activeProjectIds;
    for (const Project &project : projects) {
        if (project.status == ProjectStatus::Aktiv) {
            activeProjectIds.insert(project.id);
        }
    }
    for (const QVariantMap &record : activityRecords) {
        const Activity activity = activityFromRecord(record);
        if (!activeProjectIds.contains(activity.projectId) || remainingHours(activity, entries, now) <= 0.0) {
            continue;
        }
        for (const Block &block : input.fixedBlocks) {
            if (block.activityId != activity.id || !block.fixed || !block.begin.isValid()
                || !block.end.isValid() || block.begin > now || block.end >= now) {
                continue;
            }
            const DelayAssessment assessment = assessDelay(block.end, now);
            if (assessment.delayed) {
                return DelayMatch{activity.projectId, activity.id, assessment};
            }
        }
    }
    return std::nullopt;
}

bool MonitorService::recordEvent(const QString &event, const QString &detail, const QDateTime &timestamp)
{
    EventLog log;
    log.timestamp = timestamp;
    log.source = QStringLiteral("Überwachung");
    log.event = event;
    log.detail = detail;
    bool ok = false;
    const int id = m_storage.insert(Table::Ereignisprotokoll, toRecord(log), &ok);
    if (!ok || id <= 0) {
        m_lastError = m_storage.lastError();
        return false;
    }
    return true;
}

bool MonitorService::fail(const QString &message)
{
    m_lastError = message;
    return false;
}

}
