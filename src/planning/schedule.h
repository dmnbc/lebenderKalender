#pragma once

#include "planning/candidates.h"

#include <QPair>
#include <optional>

namespace lk::planning {

enum class RepeatUnit {
    Daily,
    Weekly,
    Monthly,
    Yearly
};

struct SeriesRule {
    RepeatUnit unit = RepeatUnit::Daily;
    int interval = 1;
    int count = 1;
    std::optional<QDate> until;
};

enum class ConflictKind {
    Block,
    Absence
};

struct Conflict {
    ConflictKind kind = ConflictKind::Block;
    Id existingId = 0;
    TimeInterval interval;
};

enum class CalendarView {
    Day,
    Week,
    Month
};

enum class CalendarItemKind {
    Block,
    TimeEntry,
    Absence
};

struct CalendarItem {
    CalendarItemKind kind = CalendarItemKind::Block;
    Id id = 0;
    QString title;
    QDateTime begin;
    QDateTime end;
};

QList<QDate> recurrenceDates(const QDate &start, const SeriesRule &rule, QString *errorMessage = nullptr);
QList<Block> createSeries(const Block &templateBlock, const SeriesRule &rule, QString *errorMessage = nullptr);
QList<Conflict> findConflicts(const Block &candidate, const CalendarInput &calendar);
QPair<QDate, QDate> viewRange(CalendarView view, const QDate &reference);
QList<CalendarItem> calendarItems(CalendarView view, const QDate &reference, const QList<Block> &blocks,
                                  const QList<TimeEntry> &entries, const QList<Absence> &absences);

}
