#include "storage/calendar_store.h"
#include "storage/mapper.h"
#include "storage/monitor_service.h"
#include "storage/project_store.h"

#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::monitor;
using namespace lk::storage;

class MonitorServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void FA_501_to_505_delayTriggersRecalculation();
    void cleanupTestCase();

private:
    void clear(Table table);

    std::unique_ptr<Storage> m_storage;
    std::unique_ptr<AppConfig> m_config;
    QTemporaryDir m_directory;
    Id m_activityId = 0;
    Id m_pastBlockId = 0;
    Id m_futureBlockId = 0;
};

void MonitorServiceTest::initTestCase()
{
    if (qEnvironmentVariableIsEmpty("LK_TEST_DB_USER")) {
        QSKIP("LK_TEST_DB_USER ist nicht gesetzt; der lokale MariaDB-Integrationstest wird übersprungen.");
    }
    QVERIFY(m_directory.isValid());
    m_config = std::make_unique<AppConfig>(m_directory.filePath(QStringLiteral("lebender-kalender.ini")));
    QList<WorkingTimeWindow> windows;
    for (int weekday = 1; weekday <= 5; ++weekday) {
        windows.append({0, weekday, QTime(8, 0), QTime(17, 0)});
    }
    m_config->setWorkingTimes(windows);
    m_config->setMinimumBlockMinutes(60);
    m_config->sync();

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

    Project project;
    project.name = QStringLiteral("Monitoring");
    project.durationHours = 8.0;
    project.latestEnd = QDate(2027, 1, 8);
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    ProjectStore projectStore(*m_storage);
    bool ok = false;
    const Id projectId = projectStore.createProject(project, &ok);
    QVERIFY2(ok, qPrintable(projectStore.lastError()));
    Project updated;
    QVERIFY2(projectStore.changeStatus(projectId, ProjectStatus::Aktiv,
                                       QDateTime(QDate(2027, 1, 4), QTime(8, 0)), updated),
             qPrintable(projectStore.lastError()));

    Activity activity;
    activity.projectId = projectId;
    activity.name = QStringLiteral("Restarbeit");
    activity.plannedHours = 8.0;
    m_activityId = m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));

    Block past;
    past.activityId = m_activityId;
    past.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    past.end = QDateTime(QDate(2027, 1, 4), QTime(12, 0));
    past.fixed = true;
    m_pastBlockId = m_storage->insert(Table::Block, toRecord(past), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));

    Block future = past;
    future.id = 0;
    future.begin = QDateTime(QDate(2027, 1, 5), QTime(8, 0));
    future.end = QDateTime(QDate(2027, 1, 5), QTime(12, 0));
    m_futureBlockId = m_storage->insert(Table::Block, toRecord(future), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

void MonitorServiceTest::FA_501_to_505_delayTriggersRecalculation()
{
    MonitorService service(*m_storage, *m_config);
    RecalculationResult result;
    QVERIFY2(service.processEvent(MonitorEvent::TimerTick, QDateTime(QDate(2027, 1, 4), QTime(13, 0)),
                                  std::nullopt, std::nullopt, &result),
             qPrintable(service.lastError()));
    QCOMPARE(result.insertedBlocks, 0);
    bool ok = false;
    QCOMPARE(m_storage->list(Table::Block, &ok).size(), 2);

    QVERIFY2(service.processEvent(MonitorEvent::ProgramStart, QDateTime(QDate(2027, 1, 4), QTime(14, 0)),
                                  std::nullopt, std::nullopt, &result),
             qPrintable(service.lastError()));
    QCOMPARE(result.examinedProjects, 1);
    QCOMPARE(result.recalculatedProjects, 1);
    QCOMPARE(result.removedBlocks, 1);
    QCOMPARE(result.insertedBlocks, 2);
    QVERIFY(result.warnings.isEmpty());
    QVERIFY(!m_storage->get(Table::Block, m_futureBlockId, &ok).has_value());
    QVERIFY(m_storage->get(Table::Block, m_pastBlockId, &ok).has_value());

    const QList<Block> blocks = CalendarStore(*m_storage).blocks(&ok);
    QVERIFY(ok);
    QCOMPARE(blocks.size(), 3);
    qint64 newMinutes = 0;
    for (const Block &block : blocks) {
        if (block.id != m_pastBlockId) {
            newMinutes += block.durationMinutes();
            QVERIFY(block.fixed);
            QVERIFY(block.begin >= QDateTime(QDate(2027, 1, 4), QTime(14, 0)));
        }
    }
    QCOMPARE(newMinutes, 480);

    const QList<QVariantMap> events = m_storage->list(Table::Ereignisprotokoll, &ok);
    QVERIFY(ok);
    QStringList eventNames;
    for (const QVariantMap &event : events) {
        eventNames.append(event.value(QStringLiteral("ereignis")).toString());
    }
    QVERIFY(eventNames.contains(QStringLiteral("E5")));
    QVERIFY(eventNames.contains(QStringLiteral("E1")));
    QVERIFY(eventNames.contains(QStringLiteral("Verzug")));
    QVERIFY(eventNames.contains(QStringLiteral("Neuberechnung")));

    const QList<QVariantMap> buffers = m_storage->list(Table::Pufferprotokoll, &ok);
    QVERIFY(ok);
    QCOMPARE(buffers.size(), 1);
    QCOMPARE(buffers.first().value(QStringLiteral("dauer_stunden")).toDouble(), 8.0);
}

void MonitorServiceTest::cleanupTestCase()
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

void MonitorServiceTest::clear(Table table)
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

QTEST_GUILESS_MAIN(MonitorServiceTest)
#include "tst_monitor_service.moc"
