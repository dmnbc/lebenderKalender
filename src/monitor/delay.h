#pragma once

#include "core/types.h"

#include <QStringList>

namespace lk::monitor {

enum class MonitorEvent {
    ProgramStart,
    TimerStopped,
    ManualTimeEntry,
    BlockElapsedOrMoved,
    TimerTick
};

struct DelayAssessment {
    bool delayed = false;
    qint64 minutesLate = 0;
    bool followingDay = false;
};

struct RecalculationResult {
    int examinedProjects = 0;
    int recalculatedProjects = 0;
    int removedBlocks = 0;
    int insertedBlocks = 0;
    QStringList warnings;
};

DelayAssessment assessDelay(const QDateTime &plannedEnd, const QDateTime &actualEnd);
QString toString(MonitorEvent event);

}
