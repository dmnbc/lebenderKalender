#include "storage/calendar_store.h"
#include "storage/mapper.h"

#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::planning;
using namespace lk::storage;

class CalendarStoreTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void FA_203_conflictsAreRejectedBeforeInsert();
    void FA_202_seriesIsInsertedAtomically();
    void exportMetadataUsesActualTimeAndLatestBuffer();
    void cleanupTestCase();

private:
    void clear(Table table);
    Block blockAt(const QDateTime &begin, const QDateTime &end);

    std::unique_ptr<Storage> m_storage;
    Id m_projectId = 0;
    Id m_activityId = 0;
};

void CalendarStoreTest::initTestCase()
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
    project.name = QStringLiteral("Kalendertest");
    project.durationHours = 20.0;
    project.latestEnd = QDate(2027, 1, 31);
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    bool ok = false;
    m_projectId = m_storage->insert(Table::Projekt, toRecord(project), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    Activity activity;
    activity.projectId = m_projectId;
    activity.name = QStringLiteral("Planung");
    activity.plannedHours = 20.0;
    m_activityId = m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

void CalendarStoreTest::FA_203_conflictsAreRejectedBeforeInsert()
{
    CalendarStore store(*m_storage);
    const QDateTime begin(QDate(2027, 1, 4), QTime(8, 0));
    Block existing = blockAt(begin, begin.addSecs(7200));
    existing.fixed = true;
    Id existingId = 0;
    QVERIFY2(store.insertBlock(existing, existingId), qPrintable(store.lastError()));

    Id rejectedId = 0;
    QVERIFY(!store.insertBlock(blockAt(begin.addSecs(3600), begin.addSecs(10800)), rejectedId));
    QVERIFY(store.lastError().contains(QStringLiteral("überschneidet")));

    Id adjacentId = 0;
    QVERIFY2(store.insertBlock(blockAt(begin.addSecs(7200), begin.addSecs(10800)), adjacentId),
             qPrintable(store.lastError()));

    Absence absence{0, AbsenceType::Urlaub, begin.addSecs(14400), begin.addSecs(18000)};
    bool ok = false;
    const int absenceId = m_storage->insert(Table::Abwesenheit, toRecord(absence), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    QVERIFY(absenceId > 0);
    QVERIFY(!store.insertBlock(blockAt(begin.addSecs(14400), begin.addSecs(18000)), rejectedId));

    QCOMPARE(store.blocks(&ok).size(), 2);
    QVERIFY(ok);
}

void CalendarStoreTest::FA_202_seriesIsInsertedAtomically()
{
    CalendarStore store(*m_storage);
    const QDateTime begin(QDate(2027, 1, 10), QTime(8, 0));
    Block series = blockAt(begin, begin.addSecs(3600));
    series.fixed = true;
    SeriesRule rule;
    rule.unit = RepeatUnit::Daily;
    rule.count = 3;
    QList<Id> ids;
    QVERIFY2(store.insertSeries(series, rule, ids), qPrintable(store.lastError()));
    QCOMPARE(ids.size(), 3);

    Block conflicting = blockAt(QDateTime(QDate(2027, 1, 4), QTime(9, 0)),
                                QDateTime(QDate(2027, 1, 4), QTime(10, 0)));
    conflicting.fixed = true;
    rule.count = 2;
    QVERIFY(!store.insertSeries(conflicting, rule, ids));
    QVERIFY(ids.isEmpty());

    bool ok = false;
    QCOMPARE(store.blocks(&ok).size(), 5);
    QVERIFY(ok);
}

void CalendarStoreTest::exportMetadataUsesActualTimeAndLatestBuffer()
{
    TimeEntry entry;
    entry.activityId = m_activityId;
    entry.type = TimeEntryType::Manuell;
    entry.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    entry.end = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    bool ok = false;
    QVERIFY(m_storage->insert(Table::Zeiterfassung, toRecord(entry), &ok) > 0);

    BufferLog older;
    older.projectId = m_projectId;
    older.timestamp = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    older.durationHours = 20.0;
    older.latestEnd = QDate(2027, 1, 31);
    older.calculatedEnd = QDate(2027, 1, 20).startOfDay();
    older.bufferHours = 1.0;
    QVERIFY(m_storage->insert(Table::Pufferprotokoll, toRecord(older), &ok) > 0);
    BufferLog latest = older;
    latest.id = 0;
    latest.timestamp = older.timestamp.addDays(1);
    latest.bufferHours = 3.25;
    QVERIFY(m_storage->insert(Table::Pufferprotokoll, toRecord(latest), &ok) > 0);

    const QList<Block> blocks = CalendarStore(*m_storage).blocks(&ok);
    QVERIFY(ok);
    QVERIFY(!blocks.isEmpty());
    QCOMPARE(blocks.first().remainingHours, 19.0);
    QCOMPARE(blocks.first().bufferHours, 3.25);
}

void CalendarStoreTest::cleanupTestCase()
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

void CalendarStoreTest::clear(Table table)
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

Block CalendarStoreTest::blockAt(const QDateTime &begin, const QDateTime &end)
{
    Block block;
    block.activityId = m_activityId;
    block.begin = begin;
    block.end = end;
    return block;
}

QTEST_GUILESS_MAIN(CalendarStoreTest)
#include "tst_calendar_store.moc"
