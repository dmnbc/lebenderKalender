#include "core/timekeeping.h"
#include "planning/schedule.h"

#include <QTest>

using namespace lk;
using namespace lk::planning;

class ScheduleTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_202_dailySeriesUsesCount();
    void FA_202_weeklySeriesUsesEndDate();
    void FA_202_monthlySeriesClampsMissingDay();
    void FA_202_yearlySeriesHandlesLeapDay();
    void invalidSeriesIsRejected();
    void FA_203_blockConflictIsDetected();
    void FA_203_absenceConflictIsDetected();
    void FA_203_adjacentBlockIsAllowed();
    void FA_201_viewRangesAndItems();
};

void ScheduleTest::FA_202_dailySeriesUsesCount()
{
    Block block;
    block.activityId = 5;
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    block.fixed = true;
    SeriesRule rule;
    rule.unit = RepeatUnit::Daily;
    rule.count = 3;

    const QList<Block> result = createSeries(block, rule);
    QCOMPARE(result.size(), 3);
    QCOMPARE(result.at(0).begin.date(), QDate(2027, 1, 4));
    QCOMPARE(result.at(1).begin.date(), QDate(2027, 1, 5));
    QCOMPARE(result.at(2).begin.date(), QDate(2027, 1, 6));
    QCOMPARE(result.at(2).durationMinutes(), 60);
}

void ScheduleTest::FA_202_weeklySeriesUsesEndDate()
{
    SeriesRule rule;
    rule.unit = RepeatUnit::Weekly;
    rule.count = 0;
    rule.until = QDate(2027, 1, 15);
    const QList<QDate> result = recurrenceDates(QDate(2027, 1, 4), rule);
    QCOMPARE(result, QList<QDate>({QDate(2027, 1, 4), QDate(2027, 1, 11)}));
}

void ScheduleTest::FA_202_monthlySeriesClampsMissingDay()
{
    SeriesRule rule;
    rule.unit = RepeatUnit::Monthly;
    rule.count = 3;
    const QList<QDate> result = recurrenceDates(QDate(2027, 1, 31), rule);
    QCOMPARE(result, QList<QDate>({QDate(2027, 1, 31), QDate(2027, 2, 28), QDate(2027, 3, 31)}));
}

void ScheduleTest::FA_202_yearlySeriesHandlesLeapDay()
{
    SeriesRule rule;
    rule.unit = RepeatUnit::Yearly;
    rule.count = 2;
    const QList<QDate> result = recurrenceDates(QDate(2028, 2, 29), rule);
    QCOMPARE(result, QList<QDate>({QDate(2028, 2, 29), QDate(2029, 2, 28)}));
}

void ScheduleTest::invalidSeriesIsRejected()
{
    SeriesRule rule;
    rule.count = 0;
    QString error;
    QVERIFY(recurrenceDates(QDate(2027, 1, 4), rule, &error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void ScheduleTest::FA_203_blockConflictIsDetected()
{
    Block existing;
    existing.id = 1;
    existing.fixed = true;
    existing.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    existing.end = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    Block candidate;
    candidate.begin = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    candidate.end = QDateTime(QDate(2027, 1, 4), QTime(11, 0));
    CalendarInput calendar;
    calendar.fixedBlocks = {existing};

    const QList<Conflict> result = findConflicts(candidate, calendar);
    QCOMPARE(result.size(), 1);
    QVERIFY(result.first().kind == ConflictKind::Block);
    QCOMPARE(result.first().existingId, 1);
}

void ScheduleTest::FA_203_absenceConflictIsDetected()
{
    CalendarInput calendar;
    calendar.absences = {{7, AbsenceType::Urlaub, QDateTime(QDate(2027, 1, 4), QTime(8, 0)),
                          QDateTime(QDate(2027, 1, 4), QTime(17, 0))}};
    Block candidate;
    candidate.begin = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    candidate.end = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    const QList<Conflict> result = findConflicts(candidate, calendar);
    QCOMPARE(result.size(), 1);
    QVERIFY(result.first().kind == ConflictKind::Absence);
}

void ScheduleTest::FA_203_adjacentBlockIsAllowed()
{
    Block existing;
    existing.id = 1;
    existing.fixed = true;
    existing.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    existing.end = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    Block candidate;
    candidate.begin = existing.end;
    candidate.end = existing.end.addSecs(3600);
    CalendarInput calendar;
    calendar.fixedBlocks = {existing};
    QVERIFY(findConflicts(candidate, calendar).isEmpty());
}

void ScheduleTest::FA_201_viewRangesAndItems()
{
    const QDate reference(2027, 1, 6);
    const QPair<QDate, QDate> expectedDay(reference, reference);
    const QPair<QDate, QDate> expectedWeek(QDate(2027, 1, 4), QDate(2027, 1, 10));
    const QPair<QDate, QDate> expectedMonth(QDate(2027, 1, 1), QDate(2027, 1, 31));
    QCOMPARE(viewRange(CalendarView::Day, reference), expectedDay);
    QCOMPARE(viewRange(CalendarView::Week, reference), expectedWeek);
    QCOMPARE(viewRange(CalendarView::Month, reference), expectedMonth);

    Block fixed;
    fixed.id = 1;
    fixed.fixed = true;
    fixed.projectName = QStringLiteral("Projekt");
    fixed.activityName = QStringLiteral("Tätigkeit");
    fixed.begin = QDateTime(QDate(2027, 1, 6), QTime(8, 0));
    fixed.end = QDateTime(QDate(2027, 1, 6), QTime(9, 0));
    Block proposed = fixed;
    proposed.id = 2;
    proposed.fixed = false;
    proposed.begin = fixed.begin.addSecs(3600);
    proposed.end = fixed.end.addSecs(3600);

    TimeEntry entry = makeTimerEntry(3, fixed.end);
    entry.id = 3;
    entry.end = fixed.end.addSecs(3600);
    Absence absence{4, AbsenceType::Feiertag, QDateTime(QDate(2027, 1, 7), QTime(0, 0)),
                    QDateTime(QDate(2027, 1, 8), QTime(0, 0))};

    const QList<CalendarItem> items = calendarItems(CalendarView::Week, reference, {fixed, proposed}, {entry}, {absence});
    QCOMPARE(items.size(), 3);
    QCOMPARE(items.at(0).title, QStringLiteral("Projekt: Tätigkeit"));
    QVERIFY(items.at(1).kind == CalendarItemKind::TimeEntry);
    QVERIFY(items.at(2).kind == CalendarItemKind::Absence);
}

QTEST_GUILESS_MAIN(ScheduleTest)
#include "tst_schedule.moc"
