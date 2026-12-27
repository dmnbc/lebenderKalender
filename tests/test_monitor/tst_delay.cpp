#include "monitor/delay.h"

#include <QTest>

using namespace lk::monitor;

class DelayTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_503_oneHourIsNotDelay();
    void FA_503_exactlyTwoHoursIsDelay();
    void FA_503_followingDayIsDelay();
    void earlierEndIsNotDelay();
    void invalidDatesAreNotDelay();
    void eventCodesAreStable();
};

void DelayTest::FA_503_oneHourIsNotDelay()
{
    const QDateTime planned(QDate(2027, 1, 4), QTime(10, 0));
    const DelayAssessment result = assessDelay(planned, planned.addSecs(3600));
    QVERIFY(!result.delayed);
    QCOMPARE(result.minutesLate, 60);
}

void DelayTest::FA_503_exactlyTwoHoursIsDelay()
{
    const QDateTime planned(QDate(2027, 1, 4), QTime(10, 0));
    const DelayAssessment result = assessDelay(planned, planned.addSecs(7200));
    QVERIFY(result.delayed);
    QCOMPARE(result.minutesLate, 120);
    QVERIFY(!result.followingDay);
}

void DelayTest::FA_503_followingDayIsDelay()
{
    const QDateTime planned(QDate(2027, 1, 4), QTime(23, 30));
    const DelayAssessment result = assessDelay(planned, planned.addSecs(3600));
    QVERIFY(result.delayed);
    QVERIFY(result.followingDay);
}

void DelayTest::earlierEndIsNotDelay()
{
    const QDateTime planned(QDate(2027, 1, 4), QTime(10, 0));
    QVERIFY(!assessDelay(planned, planned.addSecs(-10800)).delayed);
}

void DelayTest::invalidDatesAreNotDelay()
{
    QVERIFY(!assessDelay(QDateTime(), QDateTime::currentDateTime()).delayed);
}

void DelayTest::eventCodesAreStable()
{
    QCOMPARE(toString(MonitorEvent::ProgramStart), QStringLiteral("E1"));
    QCOMPARE(toString(MonitorEvent::TimerStopped), QStringLiteral("E2"));
    QCOMPARE(toString(MonitorEvent::ManualTimeEntry), QStringLiteral("E3"));
    QCOMPARE(toString(MonitorEvent::BlockElapsedOrMoved), QStringLiteral("E4"));
    QCOMPARE(toString(MonitorEvent::TimerTick), QStringLiteral("E5"));
}

QTEST_GUILESS_MAIN(DelayTest)
#include "tst_delay.moc"
