#include "core/lifecycle.h"

#include <QTest>

using namespace lk;

class LifecycleTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_401_statusValuesRoundTrip();
    void statusTransitionsMatchSpecification();
    void FA_403_futureFixedBlocksAreSelected();
    void terminalStatesHaveNoSuccessor();
};

void LifecycleTest::FA_401_statusValuesRoundTrip()
{
    const QList<ProjectStatus> statuses = {ProjectStatus::Geplant, ProjectStatus::Aktiv, ProjectStatus::Abgeschlossen,
                                           ProjectStatus::VorzeitigBeendet, ProjectStatus::Abgebrochen};
    for (ProjectStatus status : statuses) {
        const auto parsed = projectStatusFromString(toString(status));
        QVERIFY(parsed.has_value());
        QVERIFY(*parsed == status);
    }
}

void LifecycleTest::statusTransitionsMatchSpecification()
{
    QVERIFY(canTransition(ProjectStatus::Geplant, ProjectStatus::Aktiv));
    QVERIFY(canTransition(ProjectStatus::Geplant, ProjectStatus::Abgebrochen));
    QVERIFY(canTransition(ProjectStatus::Aktiv, ProjectStatus::Abgeschlossen));
    QVERIFY(canTransition(ProjectStatus::Aktiv, ProjectStatus::VorzeitigBeendet));
    QVERIFY(canTransition(ProjectStatus::Aktiv, ProjectStatus::Abgebrochen));
    QVERIFY(!canTransition(ProjectStatus::Geplant, ProjectStatus::Abgeschlossen));
    QVERIFY(!canTransition(ProjectStatus::Geplant, ProjectStatus::VorzeitigBeendet));
    QVERIFY(!canTransition(ProjectStatus::Abgeschlossen, ProjectStatus::Aktiv));
}

void LifecycleTest::FA_403_futureFixedBlocksAreSelected()
{
    const QDateTime now(QDate(2027, 1, 4), QTime(8, 0));
    Block future;
    future.id = 1;
    future.projectId = 7;
    future.fixed = true;
    future.begin = now.addDays(1);
    future.end = future.begin.addSecs(3600);
    Block begun = future;
    begun.id = 2;
    begun.begin = now.addSecs(-60);
    Block unfixed = future;
    unfixed.id = 3;
    unfixed.fixed = false;
    Block otherProject = future;
    otherProject.id = 4;
    otherProject.projectId = 8;

    QCOMPARE(futureFixedBlockIds({future, begun, unfixed, otherProject}, 7, now), QList<Id>({1}));
}

void LifecycleTest::terminalStatesHaveNoSuccessor()
{
    QVERIFY(isTerminalStatus(ProjectStatus::Abgeschlossen));
    QVERIFY(isTerminalStatus(ProjectStatus::VorzeitigBeendet));
    QVERIFY(isTerminalStatus(ProjectStatus::Abgebrochen));
    QVERIFY(!isTerminalStatus(ProjectStatus::Aktiv));
    QVERIFY(!canTransition(ProjectStatus::Abgebrochen, ProjectStatus::Geplant));
}

QTEST_GUILESS_MAIN(LifecycleTest)
#include "tst_lifecycle.moc"
