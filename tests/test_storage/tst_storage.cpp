#include "storage/mapper.h"
#include "storage/storage.h"

#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::storage;

class StorageTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void schemaInitializationIsIdempotent();
    void crudWorksForEveryTable();
    void unknownColumnsAreRejected();
    void cleanupTestCase();

private:
    void clear(Table table);
    void insertRecord(Table table, const QVariantMap &values, int &id);
    void updateRecord(Table table, int id, const QVariantMap &values);
    void checkValue(Table table, int id, const QString &key, const QVariant &expected);
    void removeRecord(Table table, int id);

    std::unique_ptr<Storage> m_storage;
};

void StorageTest::initTestCase()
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
}

void StorageTest::schemaInitializationIsIdempotent()
{
    QVERIFY2(m_storage->initialize(), qPrintable(m_storage->lastError()));
}

void StorageTest::crudWorksForEveryTable()
{
    clear(Table::Ereignisprotokoll);
    clear(Table::Pufferprotokoll);
    clear(Table::Block);
    clear(Table::Zeiterfassung);
    clear(Table::Abwesenheit);
    clear(Table::Arbeitszeitfenster);
    clear(Table::Taetigkeit);
    clear(Table::Projekt);

    const QDateTime now(QDate(2027, 1, 4), QTime(8, 0));
    Project project{0, QStringLiteral("Projekt 'A'"), 20.0, QDate(2027, 1, 8), ProjectStatus::Aktiv, now};
    int projectId = 0;
    insertRecord(Table::Projekt, toRecord(project), projectId);
    checkValue(Table::Projekt, projectId, QStringLiteral("name"), project.name);
    project.name = QStringLiteral("Projekt aktualisiert");
    updateRecord(Table::Projekt, projectId, toRecord(project));
    checkValue(Table::Projekt, projectId, QStringLiteral("name"), project.name);

    Activity activity{0, projectId, QStringLiteral("Konzeption"), 20.0};
    int activityId = 0;
    insertRecord(Table::Taetigkeit, toRecord(activity), activityId);
    activity.plannedHours = 18.5;
    updateRecord(Table::Taetigkeit, activityId, toRecord(activity));
    checkValue(Table::Taetigkeit, activityId, QStringLiteral("geplante_stunden"), QStringLiteral("18.50"));

    TimeEntry entry{0, activityId, TimeEntryType::Timer, now, now.addSecs(3600)};
    int entryId = 0;
    insertRecord(Table::Zeiterfassung, toRecord(entry), entryId);
    entry.end = now.addSecs(7200);
    updateRecord(Table::Zeiterfassung, entryId, toRecord(entry));
    checkValue(Table::Zeiterfassung, entryId, QStringLiteral("ende"), entry.end->toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    Block block;
    block.activityId = activityId;
    block.projectId = projectId;
    block.begin = now;
    block.end = now.addSecs(3600);
    int blockId = 0;
    insertRecord(Table::Block, toRecord(block), blockId);
    block.fixed = true;
    updateRecord(Table::Block, blockId, toRecord(block));
    checkValue(Table::Block, blockId, QStringLiteral("fixiert"), QStringLiteral("1"));

    WorkingTimeWindow window{0, 1, QTime(8, 0), QTime(17, 0)};
    int windowId = 0;
    insertRecord(Table::Arbeitszeitfenster, toRecord(window), windowId);
    window.end = QTime(16, 0);
    updateRecord(Table::Arbeitszeitfenster, windowId, toRecord(window));
    checkValue(Table::Arbeitszeitfenster, windowId, QStringLiteral("ende"), QStringLiteral("16:00:00"));

    Absence absence{0, AbsenceType::Urlaub, now, now.addDays(1)};
    int absenceId = 0;
    insertRecord(Table::Abwesenheit, toRecord(absence), absenceId);
    absence.type = AbsenceType::Feiertag;
    updateRecord(Table::Abwesenheit, absenceId, toRecord(absence));
    checkValue(Table::Abwesenheit, absenceId, QStringLiteral("art"), QStringLiteral("feiertag"));

    BufferLog buffer{0, projectId, now, 20.0, QDate(2027, 1, 8), now.addDays(2), 3.25};
    int bufferId = 0;
    insertRecord(Table::Pufferprotokoll, toRecord(buffer), bufferId);
    buffer.bufferHours = 4.5;
    updateRecord(Table::Pufferprotokoll, bufferId, toRecord(buffer));
    checkValue(Table::Pufferprotokoll, bufferId, QStringLiteral("puffer_stunden"), QStringLiteral("4.50"));

    EventLog event{0, now, QStringLiteral("Test"), QStringLiteral("E1"), QStringLiteral("Start")};
    int eventId = 0;
    insertRecord(Table::Ereignisprotokoll, toRecord(event), eventId);
    event.detail = QStringLiteral("Aktualisiert");
    updateRecord(Table::Ereignisprotokoll, eventId, toRecord(event));
    checkValue(Table::Ereignisprotokoll, eventId, QStringLiteral("detail"), event.detail);

    const QList<Table> tables = {Table::Projekt, Table::Taetigkeit, Table::Zeiterfassung, Table::Block,
                                 Table::Arbeitszeitfenster, Table::Abwesenheit, Table::Pufferprotokoll,
                                 Table::Ereignisprotokoll};
    for (Table table : tables) {
        bool ok = false;
        const QList<QVariantMap> records = m_storage->list(table, &ok);
        QVERIFY2(ok, qPrintable(m_storage->lastError()));
        QVERIFY(!records.isEmpty());
    }

    removeRecord(Table::Ereignisprotokoll, eventId);
    removeRecord(Table::Pufferprotokoll, bufferId);
    removeRecord(Table::Block, blockId);
    removeRecord(Table::Zeiterfassung, entryId);
    removeRecord(Table::Abwesenheit, absenceId);
    removeRecord(Table::Arbeitszeitfenster, windowId);
    removeRecord(Table::Taetigkeit, activityId);
    removeRecord(Table::Projekt, projectId);

    bool ok = false;
    QVERIFY(!m_storage->get(Table::Projekt, projectId, &ok).has_value());
    QVERIFY(ok);
}

void StorageTest::unknownColumnsAreRejected()
{
    bool ok = true;
    const int id = m_storage->insert(Table::Projekt, {
        {QStringLiteral("name"), QStringLiteral("Ungültig")},
        {QStringLiteral("unknown_column"), 1}
    }, &ok);
    QCOMPARE(id, -1);
    QVERIFY(!ok);
    QVERIFY(m_storage->lastError().contains(QStringLiteral("nicht zulässig")));
}

void StorageTest::cleanupTestCase()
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

void StorageTest::clear(Table table)
{
    bool ok = false;
    const QList<QVariantMap> records = m_storage->list(table, &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    for (const QVariantMap &record : records) {
        QVERIFY2(m_storage->remove(table, record.value(QStringLiteral("id")).toInt(), &ok), qPrintable(m_storage->lastError()));
        QVERIFY(ok);
    }
}

void StorageTest::insertRecord(Table table, const QVariantMap &values, int &id)
{
    bool ok = false;
    id = m_storage->insert(table, values, &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    QVERIFY(id > 0);
}

void StorageTest::updateRecord(Table table, int id, const QVariantMap &values)
{
    bool ok = false;
    QVERIFY2(m_storage->update(table, id, values, &ok), qPrintable(m_storage->lastError()));
    QVERIFY(ok);
}

void StorageTest::checkValue(Table table, int id, const QString &key, const QVariant &expected)
{
    bool ok = false;
    const auto record = m_storage->get(table, id, &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
    QVERIFY(record.has_value());
    QCOMPARE(record->value(key).toString(), expected.toString());
}

void StorageTest::removeRecord(Table table, int id)
{
    bool ok = false;
    QVERIFY2(m_storage->remove(table, id, &ok), qPrintable(m_storage->lastError()));
    QVERIFY(ok);
}

QTEST_GUILESS_MAIN(StorageTest)
#include "tst_storage.moc"
