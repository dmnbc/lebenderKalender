#include "planning/candidates.h"

#include <QTest>

using namespace lk;
using namespace lk::planning;

class CandidateTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_307_workingWindowDefinesCandidates();
    void FA_304_fixedBlockReducesCandidates();
    void FA_304_unfixedBlockIsIgnored();
    void FA_504_absenceReducesCandidates();
    void FA_505_fullDayAbsenceRemovesCandidates();
    void overlappingWindowsAreMerged();
    void weekendWithoutWindowIsEmpty();
    void adjacentIntervalsDoNotOverlap();

private:
    CalendarInput calendar();
};

CalendarInput CandidateTest::calendar()
{
    CalendarInput input;
    input.workingTimes = {
        {0, 1, QTime(8, 0), QTime(17, 0)},
        {0, 2, QTime(8, 0), QTime(17, 0)},
        {0, 3, QTime(8, 0), QTime(17, 0)},
        {0, 4, QTime(8, 0), QTime(17, 0)},
        {0, 5, QTime(8, 0), QTime(16, 0)}
    };
    return input;
}

void CandidateTest::FA_307_workingWindowDefinesCandidates()
{
    const QList<TimeInterval> result = candidateTimesForDay(QDate(2027, 1, 4), calendar());
    QCOMPARE(result.size(), 1);
    QCOMPARE(result.first().begin, QDateTime(QDate(2027, 1, 4), QTime(8, 0)));
    QCOMPARE(result.first().end, QDateTime(QDate(2027, 1, 4), QTime(17, 0)));
    QCOMPARE(result.first().durationMinutes(), 540);
}

void CandidateTest::FA_304_fixedBlockReducesCandidates()
{
    CalendarInput input = calendar();
    Block block;
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(11, 0));
    block.fixed = true;
    input.fixedBlocks = {block};

    const QList<TimeInterval> result = candidateTimesForDay(QDate(2027, 1, 4), input);
    QCOMPARE(result.size(), 2);
    QCOMPARE(result.at(0).end, block.begin);
    QCOMPARE(result.at(1).begin, block.end);
    QCOMPARE(result.at(0).durationMinutes() + result.at(1).durationMinutes(), 480);
}

void CandidateTest::FA_304_unfixedBlockIsIgnored()
{
    CalendarInput input = calendar();
    Block block;
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(11, 0));
    block.fixed = false;
    input.fixedBlocks = {block};

    const QList<TimeInterval> result = candidateTimesForDay(QDate(2027, 1, 4), input);
    QCOMPARE(result.size(), 1);
    QCOMPARE(result.first().durationMinutes(), 540);
}

void CandidateTest::FA_504_absenceReducesCandidates()
{
    CalendarInput input = calendar();
    input.absences = {{0, AbsenceType::Sonstige, QDateTime(QDate(2027, 1, 4), QTime(12, 0)),
                       QDateTime(QDate(2027, 1, 4), QTime(13, 0))}};

    const QList<TimeInterval> result = candidateTimesForDay(QDate(2027, 1, 4), input);
    QCOMPARE(result.size(), 2);
    QCOMPARE(result.at(0).durationMinutes() + result.at(1).durationMinutes(), 480);
}

void CandidateTest::FA_505_fullDayAbsenceRemovesCandidates()
{
    CalendarInput input = calendar();
    input.absences = {{0, AbsenceType::Urlaub, QDateTime(QDate(2027, 1, 4), QTime(0, 0)),
                       QDateTime(QDate(2027, 1, 5), QTime(0, 0))}};
    QVERIFY(candidateTimesForDay(QDate(2027, 1, 4), input).isEmpty());
}

void CandidateTest::overlappingWindowsAreMerged()
{
    CalendarInput input;
    input.workingTimes = {
        {0, 1, QTime(8, 0), QTime(12, 0)},
        {0, 1, QTime(11, 0), QTime(17, 0)}
    };
    const QList<TimeInterval> result = candidateTimesForDay(QDate(2027, 1, 4), input);
    QCOMPARE(result.size(), 1);
    QCOMPARE(result.first().durationMinutes(), 540);
}

void CandidateTest::weekendWithoutWindowIsEmpty()
{
    QVERIFY(candidateTimesForDay(QDate(2027, 1, 9), calendar()).isEmpty());
}

void CandidateTest::adjacentIntervalsDoNotOverlap()
{
    const TimeInterval left{QDateTime(QDate(2027, 1, 4), QTime(8, 0)),
                            QDateTime(QDate(2027, 1, 4), QTime(9, 0))};
    const TimeInterval adjacent{QDateTime(QDate(2027, 1, 4), QTime(9, 0)),
                                QDateTime(QDate(2027, 1, 4), QTime(10, 0))};
    const TimeInterval overlapping{QDateTime(QDate(2027, 1, 4), QTime(8, 30)),
                                   QDateTime(QDate(2027, 1, 4), QTime(9, 30))};
    QVERIFY(!overlaps(left, adjacent));
    QVERIFY(overlaps(left, overlapping));
}

QTEST_GUILESS_MAIN(CandidateTest)
#include "tst_candidates.moc"
