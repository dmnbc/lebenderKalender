#pragma once

#include "monitor/delay.h"
#include "storage/config.h"
#include "storage/storage.h"

namespace lk::storage {

class MonitorService
{
public:
    MonitorService(Storage &storage, const AppConfig &config);

    bool processEvent(monitor::MonitorEvent event, const QDateTime &now,
                      const std::optional<QDateTime> &plannedEnd = std::nullopt,
                      const std::optional<QDateTime> &actualEnd = std::nullopt,
                      monitor::RecalculationResult *result = nullptr);
    bool recalculateActiveProjects(const QDateTime &now, monitor::RecalculationResult &result);
    QString lastError() const;

private:
    struct DelayMatch {
        Id projectId = 0;
        Id activityId = 0;
        monitor::DelayAssessment assessment;
    };

    std::optional<DelayMatch> detectDelay(const QDateTime &now);
    bool recordEvent(const QString &event, const QString &detail, const QDateTime &timestamp);
    bool fail(const QString &message);

    Storage &m_storage;
    const AppConfig &m_config;
    QString m_lastError;
};

}
