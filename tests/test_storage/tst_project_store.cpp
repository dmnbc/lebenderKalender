#include "core/timekeeping.h"
#include "storage/calendar_store.h"
#include "storage/mapper.h"
#include "storage/project_store.h"

#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::planning;
using namespace lk::storage;

class ProjectStoreTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void FA_402_completionKeepsBlocks();
    void FA_403_earlyEndFreesFutureBlocks();
    void FA_404_abortFreesBlocksAndKeepsActualTimes();
    void invalidTransitionIsRejected();
    void cleanupTestCase();

private:
    void clear(Table table);
    void createActiveProject(const QString &name, Id &projectId, Id &activityId);
    void insertBlock(Id activityId, Id projectId, const QDateTime &begin, bool fixed, Id &blockId);

    std::unique_ptr<Storage> m_storage;
};

void ProjectStoreTest::initTestCase()
{
    if (qEnvironmentVariableIsEmpty("LK_TEST_DB_USER")) {
        QSKIP("LK_TEST_DB_USER ist nicht gesetzt; der lokale MariaDB-Integrationstest wird übersprungen.");
    }
    DatabaseConfig config;
    config.host = qEnvironmentVariable("LK_TEST_DB_HOST");
    if (config.host.isEmpty()) {
        config.host = QStringLiteral("localhost");
    }
    config.port = qEnvironmentVariableIntValue("LK_TEST_DB_PORT");
    if (config.port == 0) {
        config.port = 3306;
    }
    config.schema = qEnvironmentVariable("LK_TEST_DB_SCHEMA");
    if (config.schema.isEmpty()) {
        config.schema = QStringLiteral("lebender_kalender_test");
    }
    config.user = qEnvironmentVariable("LK_TEST_DB_USER");
    config.password = qEnvironmentVariable("LK_TEST_DB_PASSWORD");
    m_storage = std::make_unique<Storage>(config);
    if (!m_storage->initialize()) {
        QFAIL(qPrintable(m_storage->lastError()));
    }
    clear(Table::Ereignisprotokoll);
    clear(Table::Pufferprotokoll);
    clear(Table::Block);
    clear(Table::Zeiterfassung);
    clear(Table::Abwesenheit);
    clear(Table::Arbeitszeitfenster);
    clear(Table::Taetigkeit);
    clear(Table::Projekt);
}

void ProjectStoreTest::FA_402_completionKeepsBlocks()
{
    Id projectId = 0;
    Id activityId = 0;
    createActiveProject(QStringLiteral("Abschluss"), projectId, activityId);
    Id blockId = 0;
    insertBlock(activityId, projectId, QDateTime(QDate(2027, 1, 10), QTime(12, 0)), true, blockId);

    ProjectStore store(*m_storage);
    Project updated;
    QVERIFY2(store.changeStatus(projectId, ProjectStatus::Abgeschlossen,
                                QDateTime(QDate(2027, 1, 4), QTime(8, 0)), updated),
             qPrintable(store.lastError()));
    QVERIFY(updated.status == ProjectStatus::Abgeschlossen);
    bool ok = false;
    QVERIFY(m_storage->get(Table::Block, blockId, &ok).has_value());
    QVERIFY(ok);
}

void ProjectStoreTest::FA_403_earlyEndFreesFutureBlocks()
{
    Id projectId = 0;
    Id activityId = 0;
    createActiveProject(QStringLiteral("Vorzeitig"), projectId, activityId);
    Id futureId = 0;
    Id pastId = 0;
    Id unfixedId = 0;
    insertBlock(activityId, projectId, QDateTime(QDate(2027, 1, 5), QTime(12, 0)), true, futureId);
    insertBlock(activityId, projectId, QDateTime(QDate(2027, 1, 3), QTime(8, 0)), true, pastId);
    insertBlock(activityId, projectId, QDateTime(QDate(2027, 1, 5), QTime(14, 0)), false, unfixedId);

    TimeEntry entry = makeTimerEntry(activityId, QDateTime(QDate(2027, 1, 3), QTime(8, 0)));
    entry.end = QDateTime(QDate(2027, 1, 3), QTime(9, 0));
    bool ok = false;
    QVERIFY(m_storage->insert(Table::Zeiterfassung, toRecord(entry), &ok) > 0);

    ProjectStore store(*m_storage);
    Project updated;
    QVERIFY2(store.changeStatus(projectId, ProjectStatus::VorzeitigBeendet,
                                QDateTime(QDate(2027, 1, 4), QTime(8, 0)), updated),
             qPrintable(store.lastError()));
    QVERIFY(updated.status == ProjectStatus::VorzeitigBeendet);
    QVERIFY(!m_storage->get(Table::Block, futureId, &ok).has_value());
    QVERIFY(m_storage->get(Table::Block, pastId, &ok).has_value());
    QVERIFY(m_storage->get(Table::Block, unfixedId, &ok).has_value());
    QCOMPARE(m_storage->list(Table::Zeiterfassung, &ok).size(), 1);

    CalendarInput input = CalendarStore(*m_storage).calendarInput(&ok);
    QVERIFY(ok);
    input.workingTimes = {{0, 2, QTime(8, 0), QTime(17, 0)}};
    const QList<TimeInterval> candidates = candidateTimesForDay(QDate(2027, 1, 5), input);
    QCOMPARE(candidates.size(), 1);
    QCOMPARE(candidates.first().durationMinutes(), 540);
}

void ProjectStoreTest::FA_404_abortFreesBlocksAndKeepsActualTimes()
{
    Id projectId = 0;
    Id activityId = 0;
    createActiveProject(QStringLiteral("Abbruch"), projectId, activityId);
    Id blockId = 0;
    insertBlock(activityId, projectId, QDateTime(QDate(2027, 1, 5), QTime(12, 0)), true, blockId);
    TimeEntry entry = makeManualEntry(activityId, QDateTime(QDate(2027, 1, 3), QTime(8, 0)),
                                     QDateTime(QDate(2027, 1, 3), QTime(9, 0))).value();
    bool ok = false;
    QVERIFY(m_storage->insert(Table::Zeiterfassung, toRecord(entry), &ok) > 0);

    ProjectStore store(*m_storage);
    Project updated;
    QVERIFY2(store.changeStatus(projectId, ProjectStatus::Abgebrochen,
                                QDateTime(QDate(2027, 1, 4), QTime(8, 0)), updated),
             qPrintable(store.lastError()));
    QVERIFY(updated.status == ProjectStatus::Abgebrochen);
    QVERIFY(!m_storage->get(Table::Block, blockId, &ok).has_value());
    QCOMPARE(m_storage->list(Table::Zeiterfassung, &ok).size(), 2);
}

void ProjectStoreTest::invalidTransitionIsRejected()
{
    Project project;
    project.name = QStringLiteral("Unzulässig");
    project.durationHours = 1.0;
    project.latestEnd = QDate(2027, 1, 8);
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    ProjectStore store(*m_storage);
    bool ok = false;
    const Id projectId = store.createProject(project, &ok);
    QVERIFY(ok);
    Project updated;
    QVERIFY(!store.changeStatus(projectId, ProjectStatus::Abgeschlossen,
                                QDateTime(QDate(2027, 1, 4), QTime(9, 0)), updated));
    QVERIFY(store.lastError().contains(QStringLiteral("nicht zulässig")));
}

void ProjectStoreTest::cleanupTestCase()
{
    if (!m_storage) {
        return;
    }
    clear(Table::Ereignisprotokoll);
    clear(Table::Pufferprotokoll);
    clear(Table::Block);
    clear(Table::Zeiterfassung);
    clear(Table::Abwesenheit);
    clear(Table::Arbeitszeitfenster);
    clear(Table::Taetigkeit);
    clear(Table::Projekt);
}

void ProjectStoreTest::clear(Table table)
{
    bool ok = false;
    const QList<QVariantMap> records = m_storage->list(table, &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    for (const QVariantMap &record : records) {
        QVERIFY2(m_storage->remove(table, record.value(QStringLiteral("id")).toInt(), &ok),
                 qPrintable(m_storage->lastError()));
        QVERIFY(ok);
    }
}

void ProjectStoreTest::createActiveProject(const QString &name, Id &projectId, Id &activityId)
{
    Project project;
    project.name = name;
    project.durationHours = 20.0;
    project.latestEnd = QDate(2027, 1, 31);
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    ProjectStore store(*m_storage);
    bool ok = false;
    projectId = store.createProject(project, &ok);
    QVERIFY2(ok, qPrintable(store.lastError()));
    Project updated;
    QVERIFY2(store.changeStatus(projectId, ProjectStatus::Aktiv,
                                QDateTime(QDate(2027, 1, 4), QTime(8, 0)), updated),
             qPrintable(store.lastError()));

    Activity activity;
    activity.projectId = projectId;
    activity.name = QStringLiteral("Tätigkeit");
    activity.plannedHours = 20.0;
    activityId = m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

void ProjectStoreTest::insertBlock(Id activityId, Id projectId, const QDateTime &begin, bool fixed, Id &blockId)
{
    Block block;
    block.activityId = activityId;
    block.projectId = projectId;
    block.begin = begin;
    block.end = begin.addSecs(3600);
    block.fixed = fixed;
    bool ok = false;
    blockId = m_storage->insert(Table::Block, toRecord(block), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

QTEST_GUILESS_MAIN(ProjectStoreTest)
#include "tst_project_store.moc"
