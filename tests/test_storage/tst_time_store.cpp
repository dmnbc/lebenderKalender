#include "storage/mapper.h"
#include "storage/time_store.h"

#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::storage;

class TimeStoreTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void FA_101_to_104_entriesAndEventsArePersisted();
    void cleanupTestCase();

private:
    void clear(Table table);

    std::unique_ptr<Storage> m_storage;
    Id m_projectId = 0;
    Id m_activityId = 0;
};

void TimeStoreTest::initTestCase()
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

    Project project;
    project.name = QStringLiteral("Zeiterfassungstest");
    project.durationHours = 10.0;
    project.latestEnd = QDate(2027, 1, 8);
    project.status = ProjectStatus::Aktiv;
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    bool ok = false;
    m_projectId = m_storage->insert(Table::Projekt, toRecord(project), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));

    Activity activity;
    activity.projectId = m_projectId;
    activity.name = QStringLiteral("Entwicklung");
    activity.plannedHours = 10.0;
    m_activityId = m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

void TimeStoreTest::FA_101_to_104_entriesAndEventsArePersisted()
{
    TimeStore store(*m_storage);
    const QDateTime begin(QDate(2027, 1, 4), QTime(8, 0));
    TimeEntry timer;
    QVERIFY2(store.startTimer(m_activityId, begin, timer), qPrintable(store.lastError()));
    QVERIFY(timer.id > 0);
    QVERIFY(store.activeTimer().has_value());

    TimeEntry secondTimer;
    QVERIFY(!store.startTimer(m_activityId, begin.addSecs(60), secondTimer));
    QVERIFY(store.lastError().contains(QStringLiteral("bereits")));

    TimeEntry stopped;
    QVERIFY2(store.stopActiveTimer(begin.addSecs(5400), stopped), qPrintable(store.lastError()));
    QCOMPARE(stopped.durationMinutes(), 90);
    QVERIFY(!store.activeTimer().has_value());

    Id manualId = 0;
    QVERIFY2(store.addManualEntry(m_activityId, begin.addSecs(7200), begin.addSecs(10800), manualId),
             qPrintable(store.lastError()));
    QVERIFY(manualId > 0);

    Block calendarBlock;
    calendarBlock.activityId = m_activityId;
    calendarBlock.begin = begin.addSecs(14400);
    calendarBlock.end = begin.addSecs(18000);
    Id calendarEntryId = 0;
    QVERIFY2(store.addCalendarBlock(calendarBlock, calendarEntryId), qPrintable(store.lastError()));
    QVERIFY(calendarEntryId > 0);

    bool ok = false;
    const QList<TimeEntry> entries = store.entries(&ok);
    QVERIFY(ok);
    QCOMPARE(entries.size(), 3);
    QCOMPARE(recordedHours(entries, m_activityId, begin.addSecs(20000)), 3.5);

    Activity activity;
    activity.id = m_activityId;
    activity.name = QStringLiteral("Entwicklung");
    activity.plannedHours = 10.0;
    const QList<TimeComparison> comparison = comparePlannedActual({activity}, entries, begin.addSecs(20000));
    QCOMPARE(comparison.first().actualHours, 3.5);
    QCOMPARE(comparison.first().differenceHours, -6.5);

    const QList<QVariantMap> events = m_storage->list(Table::Ereignisprotokoll, &ok);
    QVERIFY(ok);
    QCOMPARE(events.size(), 2);
    QCOMPARE(events.at(0).value(QStringLiteral("ereignis")).toString(), QStringLiteral("E2"));
    QCOMPARE(events.at(1).value(QStringLiteral("ereignis")).toString(), QStringLiteral("E3"));

    const QList<QVariantMap> blocks = m_storage->list(Table::Block, &ok);
    QVERIFY(ok);
    QCOMPARE(blocks.size(), 1);
    QCOMPARE(blocks.first().value(QStringLiteral("typ")).toString(), QStringLiteral("erfasst"));
    QCOMPARE(blocks.first().value(QStringLiteral("fixiert")).toString(), QStringLiteral("1"));
}

void TimeStoreTest::cleanupTestCase()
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

void TimeStoreTest::clear(Table table)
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

QTEST_GUILESS_MAIN(TimeStoreTest)
#include "tst_time_store.moc"
