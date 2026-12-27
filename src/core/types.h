#pragma once

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QTime>

#include <optional>

namespace lk {

using Id = int;

enum class ProjectStatus {
    Geplant,
    Aktiv,
    Abgeschlossen,
    VorzeitigBeendet,
    Abgebrochen
};

enum class TimeEntryType {
    Timer,
    Manuell,
    Kalenderblock
};

enum class BlockType {
    Geplant,
    Erfasst
};

enum class AbsenceType {
    Urlaub,
    Feiertag,
    Sonstige
};

struct Project {
    Id id = 0;
    QString name;
    double durationHours = 0.0;
    QDate latestEnd;
    ProjectStatus status = ProjectStatus::Geplant;
    QDateTime createdAt;
};

struct Activity {
    Id id = 0;
    Id projectId = 0;
    QString name;
    double plannedHours = 0.0;
};

struct TimeEntry {
    Id id = 0;
    Id activityId = 0;
    TimeEntryType type = TimeEntryType::Timer;
    QDateTime begin;
    std::optional<QDateTime> end;

    qint64 durationMinutes() const;
};

struct Block {
    Id id = 0;
    Id activityId = 0;
    Id projectId = 0;
    QDateTime begin;
    QDateTime end;
    BlockType type = BlockType::Geplant;
    bool fixed = false;
    QString projectName;
    QString activityName;
    double remainingHours = 0.0;
    double bufferHours = 0.0;

    qint64 durationMinutes() const;
};

struct WorkingTimeWindow {
    Id id = 0;
    int weekday = 1;
    QTime begin;
    QTime end;
};

struct Absence {
    Id id = 0;
    AbsenceType type = AbsenceType::Sonstige;
    QDateTime from;
    QDateTime to;
};

struct BufferLog {
    Id id = 0;
    Id projectId = 0;
    QDateTime timestamp;
    double durationHours = 0.0;
    QDate latestEnd;
    QDateTime calculatedEnd;
    double bufferHours = 0.0;
};

struct EventLog {
    Id id = 0;
    QDateTime timestamp;
    QString source;
    QString event;
    QString detail;
};

QString toString(ProjectStatus status);
std::optional<ProjectStatus> projectStatusFromString(const QString &value);
QString toString(TimeEntryType type);
std::optional<TimeEntryType> timeEntryTypeFromString(const QString &value);
QString toString(BlockType type);
std::optional<BlockType> blockTypeFromString(const QString &value);
QString toString(AbsenceType type);
std::optional<AbsenceType> absenceTypeFromString(const QString &value);

}
