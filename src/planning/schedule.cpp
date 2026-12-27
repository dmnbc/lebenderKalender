#include "planning/schedule.h"

#include <algorithm>

namespace lk::planning {
namespace {

constexpr int maximumOccurrences = 10000;

QDate addMonthsClamped(const QDate &start, qint64 months)
{
    const qint64 monthIndex = static_cast<qint64>(start.year()) * 12 + start.month() - 1 + months;
    const qint64 year = monthIndex / 12;
    const qint64 month = monthIndex % 12 + 1;
    if (year < 1 || year > 9999 || month < 1 || month > 12) {
        return {};
    }
    const QDate first(static_cast<int>(year), static_cast<int>(month), 1);
    if (!first.isValid()) {
        return {};
    }
    return QDate(first.year(), first.month(), std::min(start.day(), first.daysInMonth()));
}

QDate occurrenceDate(const QDate &start, const SeriesRule &rule, int index)
{
    const qint64 offset = static_cast<qint64>(rule.interval) * index;
    switch (rule.unit) {
    case RepeatUnit::Daily:
        return start.addDays(offset);
    case RepeatUnit::Weekly:
        return start.addDays(offset * 7);
    case RepeatUnit::Monthly:
        return addMonthsClamped(start, offset);
    case RepeatUnit::Yearly:
        return addMonthsClamped(start, offset * 12);
    }
    return {};
}

bool inRange(const QDateTime &begin, const QDateTime &end, const QDateTime &rangeBegin, const QDateTime &rangeEnd)
{
    return begin.isValid() && end.isValid() && begin < end && begin < rangeEnd && rangeBegin < end;
}

}

QList<QDate> recurrenceDates(const QDate &start, const SeriesRule &rule, QString *errorMessage)
{
    QString error;
    if (!start.isValid() || rule.interval <= 0 || rule.count < 0 || (rule.count == 0 && !rule.until.has_value())) {
        error = QStringLiteral("Die Serie benötigt ein Startdatum, ein positives Intervall und eine Anzahl oder ein Enddatum.");
    } else if (rule.until.has_value() && (!rule.until->isValid() || *rule.until < start)) {
        error = QStringLiteral("Das Enddatum der Serie muss am Startdatum oder danach liegen.");
    }
    if (!error.isEmpty()) {
        if (errorMessage != nullptr) {
            *errorMessage = error;
        }
        return {};
    }

    QList<QDate> dates;
    for (int index = 0; index < maximumOccurrences; ++index) {
        if (rule.count > 0 && dates.size() >= rule.count) {
            break;
        }
        const QDate date = occurrenceDate(start, rule, index);
        if (!date.isValid()) {
            error = QStringLiteral("Die Serie überschreitet den unterstützten Datumsbereich.");
            break;
        }
        if (rule.until.has_value() && date > *rule.until) {
            break;
        }
        dates.append(date);
    }
    if (dates.isEmpty() && error.isEmpty()) {
        error = QStringLiteral("Die Serie enthält keine Termine.");
    }
    if (!error.isEmpty()) {
        if (errorMessage != nullptr) {
            *errorMessage = error;
        }
        return {};
    }
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return dates;
}

QList<Block> createSeries(const Block &templateBlock, const SeriesRule &rule, QString *errorMessage)
{
    if (!templateBlock.begin.isValid() || !templateBlock.end.isValid() || templateBlock.end <= templateBlock.begin) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Der Serientermin benötigt ein Ende nach dem Beginn.");
        }
        return {};
    }
    const QList<QDate> dates = recurrenceDates(templateBlock.begin.date(), rule, errorMessage);
    const qint64 durationSeconds = templateBlock.begin.secsTo(templateBlock.end);
    QList<Block> blocks;
    for (const QDate &date : dates) {
        Block occurrence = templateBlock;
        occurrence.id = 0;
        occurrence.begin = QDateTime(date, templateBlock.begin.time());
        occurrence.end = occurrence.begin.addSecs(durationSeconds);
        blocks.append(occurrence);
    }
    return blocks;
}

QList<Conflict> findConflicts(const Block &candidate, const CalendarInput &calendar)
{
    QList<Conflict> conflicts;
    const TimeInterval candidateInterval{candidate.begin, candidate.end};
    if (!candidateInterval.isValid()) {
        return conflicts;
    }
    for (const Block &block : calendar.fixedBlocks) {
        if (!block.fixed || (candidate.id > 0 && block.id == candidate.id)) {
            continue;
        }
        const TimeInterval interval{block.begin, block.end};
        if (overlaps(candidateInterval, interval)) {
            conflicts.append({ConflictKind::Block, block.id, interval});
        }
    }
    for (const Absence &absence : calendar.absences) {
        const TimeInterval interval{absence.from, absence.to};
        if (overlaps(candidateInterval, interval)) {
            conflicts.append({ConflictKind::Absence, absence.id, interval});
        }
    }
    return conflicts;
}

QPair<QDate, QDate> viewRange(CalendarView view, const QDate &reference)
{
    if (!reference.isValid()) {
        return {};
    }
    switch (view) {
    case CalendarView::Day:
        return {reference, reference};
    case CalendarView::Week: {
        const QDate begin = reference.addDays(1 - reference.dayOfWeek());
        return {begin, begin.addDays(6)};
    }
    case CalendarView::Month:
        return {QDate(reference.year(), reference.month(), 1), QDate(reference.year(), reference.month(), reference.daysInMonth())};
    }
    return {};
}

QList<CalendarItem> calendarItems(CalendarView view, const QDate &reference, const QList<Block> &blocks,
                                  const QList<TimeEntry> &entries, const QList<Absence> &absences)
{
    const auto range = viewRange(view, reference);
    if (!range.first.isValid() || !range.second.isValid()) {
        return {};
    }
    const QDateTime rangeBegin(range.first, QTime(0, 0));
    const QDateTime rangeEnd(range.second.addDays(1), QTime(0, 0));
    QList<CalendarItem> items;

    for (const Block &block : blocks) {
        if (!block.fixed || !inRange(block.begin, block.end, rangeBegin, rangeEnd)) {
            continue;
        }
        QString title = block.activityName;
        if (!block.projectName.isEmpty() && !block.activityName.isEmpty()) {
            title = QStringLiteral("%1: %2").arg(block.projectName, block.activityName);
        }
        if (title.isEmpty()) {
            title = QStringLiteral("Block %1").arg(block.id);
        }
        items.append({CalendarItemKind::Block, block.id, title, block.begin, block.end});
    }
    for (const TimeEntry &entry : entries) {
        if (!entry.end.has_value() || !inRange(entry.begin, *entry.end, rangeBegin, rangeEnd)) {
            continue;
        }
        items.append({CalendarItemKind::TimeEntry, entry.id, QStringLiteral("Erfasste Zeit %1").arg(entry.id),
                      entry.begin, *entry.end});
    }
    for (const Absence &absence : absences) {
        if (!inRange(absence.from, absence.to, rangeBegin, rangeEnd)) {
            continue;
        }
        items.append({CalendarItemKind::Absence, absence.id, toString(absence.type), absence.from, absence.to});
    }

    std::sort(items.begin(), items.end(), [](const CalendarItem &left, const CalendarItem &right) {
        if (left.begin == right.begin) {
            return left.end < right.end;
        }
        return left.begin < right.begin;
    });
    return items;
}

}
