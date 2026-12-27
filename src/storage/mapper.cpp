#include "storage/mapper.h"

namespace lk::storage {
namespace {

QDateTime dateTimeValue(const QVariantMap &record, const QString &key)
{
    return QDateTime::fromString(record.value(key).toString(), QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

QDate dateValue(const QVariantMap &record, const QString &key)
{
    return QDate::fromString(record.value(key).toString(), QStringLiteral("yyyy-MM-dd"));
}

QTime timeValue(const QVariantMap &record, const QString &key)
{
    return QTime::fromString(record.value(key).toString(), QStringLiteral("HH:mm:ss"));
}

}

QVariantMap toRecord(const Project &value)
{
    return {
        {QStringLiteral("name"), value.name},
        {QStringLiteral("dauer_stunden"), value.durationHours},
        {QStringLiteral("endtermin_spaetest"), value.latestEnd},
        {QStringLiteral("status"), toString(value.status)},
        {QStringLiteral("erstellt_am"), value.createdAt}
    };
}

QVariantMap toRecord(const Activity &value)
{
    return {
        {QStringLiteral("projekt_id"), value.projectId},
        {QStringLiteral("name"), value.name},
        {QStringLiteral("geplante_stunden"), value.plannedHours}
    };
}

QVariantMap toRecord(const TimeEntry &value)
{
    return {
        {QStringLiteral("taetigkeit_id"), value.activityId},
        {QStringLiteral("art"), toString(value.type)},
        {QStringLiteral("beginn"), value.begin},
        {QStringLiteral("ende"), value.end.has_value() ? QVariant(*value.end) : QVariant()}
    };
}

QVariantMap toRecord(const Block &value)
{
    return {
        {QStringLiteral("taetigkeit_id"), value.activityId},
        {QStringLiteral("beginn"), value.begin},
        {QStringLiteral("ende"), value.end},
        {QStringLiteral("typ"), toString(value.type)},
        {QStringLiteral("fixiert"), value.fixed}
    };
}

QVariantMap toRecord(const WorkingTimeWindow &value)
{
    return {
        {QStringLiteral("wochentag"), value.weekday},
        {QStringLiteral("beginn"), value.begin},
        {QStringLiteral("ende"), value.end}
    };
}

QVariantMap toRecord(const Absence &value)
{
    return {
        {QStringLiteral("art"), toString(value.type)},
        {QStringLiteral("von"), value.from},
        {QStringLiteral("bis"), value.to}
    };
}

QVariantMap toRecord(const BufferLog &value)
{
    return {
        {QStringLiteral("projekt_id"), value.projectId},
        {QStringLiteral("zeitstempel"), value.timestamp},
        {QStringLiteral("dauer_stunden"), value.durationHours},
        {QStringLiteral("endtermin"), value.latestEnd},
        {QStringLiteral("berechnetes_ende"), value.calculatedEnd},
        {QStringLiteral("puffer_stunden"), value.bufferHours}
    };
}

QVariantMap toRecord(const EventLog &value)
{
    return {
        {QStringLiteral("zeitstempel"), value.timestamp},
        {QStringLiteral("quelle"), value.source},
        {QStringLiteral("ereignis"), value.event},
        {QStringLiteral("detail"), value.detail}
    };
}

Project projectFromRecord(const QVariantMap &record)
{
    Project value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.name = record.value(QStringLiteral("name")).toString();
    value.durationHours = record.value(QStringLiteral("dauer_stunden")).toDouble();
    value.latestEnd = dateValue(record, QStringLiteral("endtermin_spaetest"));
    value.status = projectStatusFromString(record.value(QStringLiteral("status")).toString()).value_or(ProjectStatus::Geplant);
    value.createdAt = dateTimeValue(record, QStringLiteral("erstellt_am"));
    return value;
}

Activity activityFromRecord(const QVariantMap &record)
{
    Activity value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.projectId = record.value(QStringLiteral("projekt_id")).toInt();
    value.name = record.value(QStringLiteral("name")).toString();
    value.plannedHours = record.value(QStringLiteral("geplante_stunden")).toDouble();
    return value;
}

TimeEntry timeEntryFromRecord(const QVariantMap &record)
{
    TimeEntry value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.activityId = record.value(QStringLiteral("taetigkeit_id")).toInt();
    value.type = timeEntryTypeFromString(record.value(QStringLiteral("art")).toString()).value_or(TimeEntryType::Manuell);
    value.begin = dateTimeValue(record, QStringLiteral("beginn"));
    if (!record.value(QStringLiteral("ende")).isNull()) {
        value.end = dateTimeValue(record, QStringLiteral("ende"));
    }
    return value;
}

Block blockFromRecord(const QVariantMap &record)
{
    Block value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.activityId = record.value(QStringLiteral("taetigkeit_id")).toInt();
    value.begin = dateTimeValue(record, QStringLiteral("beginn"));
    value.end = dateTimeValue(record, QStringLiteral("ende"));
    value.type = blockTypeFromString(record.value(QStringLiteral("typ")).toString()).value_or(BlockType::Geplant);
    value.fixed = record.value(QStringLiteral("fixiert")).toInt() != 0;
    return value;
}

WorkingTimeWindow workingTimeFromRecord(const QVariantMap &record)
{
    WorkingTimeWindow value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.weekday = record.value(QStringLiteral("wochentag")).toInt();
    value.begin = timeValue(record, QStringLiteral("beginn"));
    value.end = timeValue(record, QStringLiteral("ende"));
    return value;
}

Absence absenceFromRecord(const QVariantMap &record)
{
    Absence value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.type = absenceTypeFromString(record.value(QStringLiteral("art")).toString()).value_or(AbsenceType::Sonstige);
    value.from = dateTimeValue(record, QStringLiteral("von"));
    value.to = dateTimeValue(record, QStringLiteral("bis"));
    return value;
}

BufferLog bufferLogFromRecord(const QVariantMap &record)
{
    BufferLog value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.projectId = record.value(QStringLiteral("projekt_id")).toInt();
    value.timestamp = dateTimeValue(record, QStringLiteral("zeitstempel"));
    value.durationHours = record.value(QStringLiteral("dauer_stunden")).toDouble();
    value.latestEnd = dateValue(record, QStringLiteral("endtermin"));
    value.calculatedEnd = dateTimeValue(record, QStringLiteral("berechnetes_ende"));
    value.bufferHours = record.value(QStringLiteral("puffer_stunden")).toDouble();
    return value;
}

EventLog eventLogFromRecord(const QVariantMap &record)
{
    EventLog value;
    value.id = record.value(QStringLiteral("id")).toInt();
    value.timestamp = dateTimeValue(record, QStringLiteral("zeitstempel"));
    value.source = record.value(QStringLiteral("quelle")).toString();
    value.event = record.value(QStringLiteral("ereignis")).toString();
    value.detail = record.value(QStringLiteral("detail")).toString();
    return value;
}

}
