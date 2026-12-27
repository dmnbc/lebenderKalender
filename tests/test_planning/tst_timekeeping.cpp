#include "core/timekeeping.h"

#include <QTest>

using namespace lk;

class TimekeepingTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_101_timerStartsAndStops();
    void FA_102_manualEntryValidatesTimes();
    void FA_103_calendarBlockBecomesTimeEntry();
    void FA_104_comparisonIncludesActiveTimer();
    void onlyOneActiveTimerIsFound();
};

void TimekeepingTest::FA_101_timerStartsAndStops()
{
    const QDateTime begin(QDate(2027, 1, 4), QTime(8, 0));
    TimeEntry entry = makeTimerEntry(42, begin);
    QVERIFY(entry.type == TimeEntryType::Timer);
    QVERIFY(!entry.end.has_value());
    QVERIFY(findActiveTimer({entry}).has_value());

    QString error;
    QVERIFY(stopTimerEntry(entry, begin.addSecs(3600), &error));
    QVERIFY(error.isEmpty());
    QCOMPARE(entry.durationMinutes(), 60);
    QVERIFY(!findActiveTimer({entry}).has_value());
    QVERIFY(!stopTimerEntry(entry, begin.addSecs(7200), &error));
    QVERIFY(!error.isEmpty());
}

void TimekeepingTest::FA_102_manualEntryValidatesTimes()
{
    const QDateTime begin(QDate(2027, 1, 4), QTime(8, 0));
    const auto entry = makeManualEntry(42, begin, begin.addSecs(5400));
    QVERIFY(entry.has_value());
    QVERIFY(entry->type == TimeEntryType::Manuell);
    QCOMPARE(entry->durationMinutes(), 90);
    QVERIFY(!makeManualEntry(42, begin, begin).has_value());
    QVERIFY(!makeManualEntry(0, begin, begin.addSecs(60)).has_value());
}

void TimekeepingTest::FA_103_calendarBlockBecomesTimeEntry()
{
    Block block;
    block.activityId = 42;
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    const TimeEntry entry = makeCalendarEntry(block);
    QVERIFY(entry.type == TimeEntryType::Kalenderblock);
    QCOMPARE(entry.activityId, 42);
    QCOMPARE(entry.durationMinutes(), 120);
}

void TimekeepingTest::FA_104_comparisonIncludesActiveTimer()
{
    Activity activity;
    activity.id = 42;
    activity.name = QStringLiteral("Entwicklung");
    activity.plannedHours = 10.0;

    TimeEntry completed = makeManualEntry(42, QDateTime(QDate(2027, 1, 4), QTime(8, 0)),
                                         QDateTime(QDate(2027, 1, 4), QTime(10, 0))).value();
    TimeEntry active = makeTimerEntry(42, QDateTime(QDate(2027, 1, 5), QTime(8, 0)));
    const QDateTime now(QDate(2027, 1, 5), QTime(9, 30));
    const QList<TimeComparison> result = comparePlannedActual({activity}, {completed, active}, now);

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.first().plannedHours, 10.0);
    QCOMPARE(result.first().actualHours, 3.5);
    QCOMPARE(result.first().differenceHours, -6.5);
}

void TimekeepingTest::onlyOneActiveTimerIsFound()
{
    const TimeEntry first = makeTimerEntry(1, QDateTime(QDate(2027, 1, 4), QTime(8, 0)));
    const TimeEntry second = makeTimerEntry(2, QDateTime(QDate(2027, 1, 4), QTime(9, 0)));
    const auto active = findActiveTimer({first, second});
    QVERIFY(active.has_value());
    QCOMPARE(active->activityId, 1);
}

QTEST_GUILESS_MAIN(TimekeepingTest)
#include "tst_timekeeping.moc"
