#include "planning/engine.h"

#include <QTest>

using namespace lk;
using namespace lk::planning;

class EngineTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_302_backwardCalculation();
    void FA_303_forwardCalculation();
    void FA_304_forwardUsesOnlyFreeTime();
    void FA_306_splittingAcrossNonContiguousBlocks();
    void FA_305_flexibleDailyDuration();
    void FA_308_bufferIsRoundedToQuarterHours();
    void FA_310_zeroBufferRequestsWarning();
    void FA_311_backwardRejectsUnusableDeadline();
    void FA_311_forwardDetectsLateEnd();
    void FA_311_suggestionAddsFiveWorkingDays();
    void invalidDurationIsRejected();

private:
    CalendarInput calendar();
    PlanningRequest request(double hours);
};

CalendarInput EngineTest::calendar()
{
    CalendarInput input;
    for (int weekday = 1; weekday <= 5; ++weekday) {
        input.workingTimes.append({0, weekday, QTime(8, 0), QTime(16, 0)});
    }
    return input;
}

PlanningRequest EngineTest::request(double hours)
{
    PlanningRequest value;
    value.projectId = 7;
    value.activityId = 11;
    value.durationHours = hours;
    value.minimumBlockMinutes = 60;
    value.horizonDays = 30;
    return value;
}

void EngineTest::FA_302_backwardCalculation()
{
    PlanningRequest input = request(20.0);
    input.latestEnd = QDate(2027, 1, 8);
    input.horizonDays = 7;

    const PlanningResult result = planBackward(input, calendar());
    QVERIFY(result.deadlineFeasible);
    QCOMPARE(result.plannedMinutes(), 20 * 60);
    QCOMPARE(result.blocks.size(), 3);
    QCOMPARE(result.calculatedStart, std::optional<QDateTime>(QDateTime(QDate(2027, 1, 6), QTime(12, 0))));
    QCOMPARE(result.calculatedEnd, std::optional<QDateTime>(QDateTime(QDate(2027, 1, 8), QTime(16, 0))));
    QCOMPARE(result.bufferHours, 8.0);
    QCOMPARE(result.blocks.at(0).projectId, 7);
    QCOMPARE(result.blocks.at(0).activityId, 11);
}

void EngineTest::FA_303_forwardCalculation()
{
    PlanningRequest input = request(20.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    input.latestEnd = QDate(2027, 1, 8);

    const PlanningResult result = planForward(input, calendar());
    QVERIFY(result.deadlineFeasible);
    QCOMPARE(result.plannedMinutes(), 20 * 60);
    QCOMPARE(result.blocks.size(), 3);
    QCOMPARE(result.calculatedEnd, std::optional<QDateTime>(QDateTime(QDate(2027, 1, 6), QTime(12, 0))));
    QCOMPARE(result.bufferHours, 60.0);
}

void EngineTest::FA_304_forwardUsesOnlyFreeTime()
{
    CalendarInput inputCalendar = calendar();
    Block fixed;
    fixed.fixed = true;
    fixed.begin = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    fixed.end = QDateTime(QDate(2027, 1, 4), QTime(12, 0));
    inputCalendar.fixedBlocks = {fixed};

    PlanningRequest input = request(4.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    input.latestEnd = QDate(2027, 1, 4);
    const PlanningResult result = planForward(input, inputCalendar);

    QVERIFY(result.deadlineFeasible);
    QCOMPARE(result.blocks.size(), 2);
    QCOMPARE(result.blocks.at(0).end, fixed.begin);
    QCOMPARE(result.blocks.at(1).begin, fixed.end);
    for (const Block &block : result.blocks) {
        QVERIFY(!overlaps({block.begin, block.end}, {fixed.begin, fixed.end}));
    }
}

void EngineTest::FA_306_splittingAcrossNonContiguousBlocks()
{
    CalendarInput inputCalendar = calendar();
    Block fixed;
    fixed.fixed = true;
    fixed.begin = QDateTime(QDate(2027, 1, 4), QTime(12, 0));
    fixed.end = QDateTime(QDate(2027, 1, 4), QTime(13, 0));
    inputCalendar.fixedBlocks = {fixed};
    inputCalendar.workingTimes = {{0, 1, QTime(8, 0), QTime(17, 0)}};

    PlanningRequest input = request(8.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    input.latestEnd = QDate(2027, 1, 4);
    const PlanningResult result = planForward(input, inputCalendar);

    QCOMPARE(result.blocks.size(), 2);
    QCOMPARE(result.blocks.at(0).durationMinutes(), 240);
    QCOMPARE(result.blocks.at(1).durationMinutes(), 240);
    QVERIFY(result.blocks.at(0).end < result.blocks.at(1).begin);
}

void EngineTest::FA_305_flexibleDailyDuration()
{
    CalendarInput inputCalendar;
    inputCalendar.workingTimes = {
        {0, 1, QTime(8, 0), QTime(16, 0)},
        {0, 5, QTime(8, 0), QTime(12, 0)}
    };
    PlanningRequest input = request(12.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    input.latestEnd = QDate(2027, 1, 8);

    const PlanningResult result = planForward(input, inputCalendar);
    QCOMPARE(result.blocks.size(), 2);
    QCOMPARE(result.blocks.at(0).durationMinutes(), 480);
    QCOMPARE(result.blocks.at(1).durationMinutes(), 240);
    QCOMPARE(result.calculatedEnd, std::optional<QDateTime>(QDateTime(QDate(2027, 1, 8), QTime(12, 0))));
}

void EngineTest::FA_308_bufferIsRoundedToQuarterHours()
{
    QCOMPARE(calculateBuffer(QDate(2027, 1, 8), QDateTime(QDate(2027, 1, 8), QTime(16, 10))), 7.75);
    QCOMPARE(calculateBuffer(QDate(2027, 1, 8), QDateTime(QDate(2027, 1, 8), QTime(16, 23))), 7.5);
}

void EngineTest::FA_310_zeroBufferRequestsWarning()
{
    CalendarInput inputCalendar;
    inputCalendar.workingTimes = {{0, 1, QTime(8, 0), QTime(23, 59)}};
    PlanningRequest input = request(1.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(22, 59));
    input.latestEnd = QDate(2027, 1, 4);

    const PlanningResult result = planForward(input, inputCalendar);
    QVERIFY(result.deadlineFeasible);
    QCOMPARE(result.bufferHours, 0.0);
    QVERIFY(result.bufferWarningNeeded);
}

void EngineTest::FA_311_backwardRejectsUnusableDeadline()
{
    PlanningRequest input = request(20.0);
    input.latestEnd = QDate(2027, 1, 4);
    input.horizonDays = 1;

    const PlanningResult result = planBackward(input, calendar());
    QVERIFY(!result.deadlineFeasible);
    QVERIFY(result.blocks.isEmpty());
    QVERIFY(!result.message.isEmpty());
}

void EngineTest::FA_311_forwardDetectsLateEnd()
{
    PlanningRequest input = request(16.0);
    input.start = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    input.latestEnd = QDate(2027, 1, 4);

    const PlanningResult result = planForward(input, calendar());
    QVERIFY(!result.deadlineFeasible);
    QVERIFY(result.bufferHours < 0.0);
    QVERIFY(!result.message.isEmpty());
}

void EngineTest::FA_311_suggestionAddsFiveWorkingDays()
{
    PlanningRequest input = request(20.0);
    const QDate suggestion = suggestNewDeadline(input, calendar(), QDate(2027, 1, 4));
    QCOMPARE(suggestion, QDate(2027, 1, 13));
}

void EngineTest::invalidDurationIsRejected()
{
    PlanningRequest input = request(0.0);
    input.latestEnd = QDate(2027, 1, 8);
    const PlanningResult result = planBackward(input, calendar());
    QVERIFY(!result.deadlineFeasible);
    QVERIFY(result.blocks.isEmpty());
    QVERIFY(!result.message.isEmpty());
}

QTEST_GUILESS_MAIN(EngineTest)
#include "tst_engine.moc"
