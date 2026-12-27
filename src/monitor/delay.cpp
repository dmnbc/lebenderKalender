#include "monitor/delay.h"

#include <algorithm>

namespace lk::monitor {

DelayAssessment assessDelay(const QDateTime &plannedEnd, const QDateTime &actualEnd)
{
    DelayAssessment assessment;
    if (!plannedEnd.isValid() || !actualEnd.isValid() || actualEnd <= plannedEnd) {
        return assessment;
    }
    assessment.minutesLate = plannedEnd.secsTo(actualEnd) / 60;
    assessment.followingDay = actualEnd.date() > plannedEnd.date();
    assessment.delayed = assessment.minutesLate >= 120 || assessment.followingDay;
    return assessment;
}

QString toString(MonitorEvent event)
{
    switch (event) {
    case MonitorEvent::ProgramStart:
        return QStringLiteral("E1");
    case MonitorEvent::TimerStopped:
        return QStringLiteral("E2");
    case MonitorEvent::ManualTimeEntry:
        return QStringLiteral("E3");
    case MonitorEvent::BlockElapsedOrMoved:
        return QStringLiteral("E4");
    case MonitorEvent::TimerTick:
        return QStringLiteral("E5");
    }
    return QStringLiteral("E1");
}

}
