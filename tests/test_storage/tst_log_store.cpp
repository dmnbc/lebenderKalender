#include "storage/log_store.h"
#include "storage/mapper.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace lk;
using namespace lk::storage;

class LogStoreTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void NF_101_storeExportsPersistedProtocols();
    void cleanupTestCase();

private:
    void clear(Table table);
    std::unique_ptr<Storage> m_storage;
    Id m_projectId = 0;
};

void LogStoreTest::initTestCase()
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
    project.name = QStringLiteral("Protokolltest");
    project.durationHours = 4.0;
    project.latestEnd = QDate(2027, 1, 8);
    project.createdAt = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    bool ok = false;
    m_projectId = m_storage->insert(Table::Projekt, toRecord(project), &ok);
    QVERIFY2(ok, qPrintable(m_storage->lastError()));
}

void LogStoreTest::NF_101_storeExportsPersistedProtocols()
{
    LogStore store(*m_storage);
    EventLog event;
    event.timestamp = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    event.source = QStringLiteral("Test");
    event.event = QStringLiteral("Statusänderung");
    event.detail = QStringLiteral("Projekt aktiviert");
    bool ok = false;
    QVERIFY(store.recordEvent(event, &ok) > 0);
    QVERIFY(ok);

    BufferLog buffer;
    buffer.projectId = m_projectId;
    buffer.timestamp = event.timestamp;
    buffer.durationHours = 4.0;
    buffer.latestEnd = QDate(2027, 1, 8);
    buffer.calculatedEnd = QDateTime(QDate(2027, 1, 5), QTime(12, 0));
    buffer.bufferHours = 1.5;
    QVERIFY(m_storage->insert(Table::Pufferprotokoll, toRecord(buffer), &ok) > 0);
    QCOMPARE(store.bufferLogs(&ok).size(), 1);
    QCOMPARE(store.eventLogs(&ok).size(), 1);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("protokoll.txt"));
    QString error;
    QVERIFY2(store.exportText(path, &error), qPrintable(error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray content = file.readAll();
    QVERIFY(content.contains("Statusänderung"));
    QVERIFY(content.contains("Puffer 1.50 h"));
}

void LogStoreTest::cleanupTestCase()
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

void LogStoreTest::clear(Table table)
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

QTEST_GUILESS_MAIN(LogStoreTest)
#include "tst_log_store.moc"
