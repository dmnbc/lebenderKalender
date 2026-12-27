#include "core/types.h"

namespace lk {

qint64 TimeEntry::durationMinutes() const
{
    if (!end.has_value() || !begin.isValid() || !end->isValid()) {
        return 0;
    }
    return begin.secsTo(*end) / 60;
}

qint64 Block::durationMinutes() const
{
    if (!begin.isValid() || !end.isValid()) {
        return 0;
    }
    return begin.secsTo(end) / 60;
}

QString toString(ProjectStatus status)
{
    switch (status) {
    case ProjectStatus::Geplant:
        return QStringLiteral("geplant");
    case ProjectStatus::Aktiv:
        return QStringLiteral("aktiv");
    case ProjectStatus::Abgeschlossen:
        return QStringLiteral("abgeschlossen");
    case ProjectStatus::VorzeitigBeendet:
        return QStringLiteral("vorzeitig beendet");
    case ProjectStatus::Abgebrochen:
        return QStringLiteral("abgebrochen");
    }
    return QStringLiteral("geplant");
}

std::optional<ProjectStatus> projectStatusFromString(const QString &value)
{
    if (value == QStringLiteral("geplant")) {
        return ProjectStatus::Geplant;
    }
    if (value == QStringLiteral("aktiv")) {
        return ProjectStatus::Aktiv;
    }
    if (value == QStringLiteral("abgeschlossen")) {
        return ProjectStatus::Abgeschlossen;
    }
    if (value == QStringLiteral("vorzeitig beendet")) {
        return ProjectStatus::VorzeitigBeendet;
    }
    if (value == QStringLiteral("abgebrochen")) {
        return ProjectStatus::Abgebrochen;
    }
    return std::nullopt;
}

QString toString(TimeEntryType type)
{
    switch (type) {
    case TimeEntryType::Timer:
        return QStringLiteral("timer");
    case TimeEntryType::Manuell:
        return QStringLiteral("manuell");
    case TimeEntryType::Kalenderblock:
        return QStringLiteral("kalenderblock");
    }
    return QStringLiteral("manuell");
}

std::optional<TimeEntryType> timeEntryTypeFromString(const QString &value)
{
    if (value == QStringLiteral("timer")) {
        return TimeEntryType::Timer;
    }
    if (value == QStringLiteral("manuell")) {
        return TimeEntryType::Manuell;
    }
    if (value == QStringLiteral("kalenderblock")) {
        return TimeEntryType::Kalenderblock;
    }
    return std::nullopt;
}

QString toString(BlockType type)
{
    return type == BlockType::Geplant ? QStringLiteral("geplant") : QStringLiteral("erfasst");
}

std::optional<BlockType> blockTypeFromString(const QString &value)
{
    if (value == QStringLiteral("geplant")) {
        return BlockType::Geplant;
    }
    if (value == QStringLiteral("erfasst")) {
        return BlockType::Erfasst;
    }
    return std::nullopt;
}

QString toString(AbsenceType type)
{
    switch (type) {
    case AbsenceType::Urlaub:
        return QStringLiteral("urlaub");
    case AbsenceType::Feiertag:
        return QStringLiteral("feiertag");
    case AbsenceType::Sonstige:
        return QStringLiteral("sonstige");
    }
    return QStringLiteral("sonstige");
}

std::optional<AbsenceType> absenceTypeFromString(const QString &value)
{
    if (value == QStringLiteral("urlaub")) {
        return AbsenceType::Urlaub;
    }
    if (value == QStringLiteral("feiertag")) {
        return AbsenceType::Feiertag;
    }
    if (value == QStringLiteral("sonstige")) {
        return AbsenceType::Sonstige;
    }
    return std::nullopt;
}

}
