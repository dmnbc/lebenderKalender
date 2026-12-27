#pragma once

#include "core/types.h"

#include <QVariantMap>

namespace lk::storage {

QVariantMap toRecord(const Project &value);
QVariantMap toRecord(const Activity &value);
QVariantMap toRecord(const TimeEntry &value);
QVariantMap toRecord(const Block &value);
QVariantMap toRecord(const WorkingTimeWindow &value);
QVariantMap toRecord(const Absence &value);
QVariantMap toRecord(const BufferLog &value);
QVariantMap toRecord(const EventLog &value);

Project projectFromRecord(const QVariantMap &record);
Activity activityFromRecord(const QVariantMap &record);
TimeEntry timeEntryFromRecord(const QVariantMap &record);
Block blockFromRecord(const QVariantMap &record);
WorkingTimeWindow workingTimeFromRecord(const QVariantMap &record);
Absence absenceFromRecord(const QVariantMap &record);
BufferLog bufferLogFromRecord(const QVariantMap &record);
EventLog eventLogFromRecord(const QVariantMap &record);

}
