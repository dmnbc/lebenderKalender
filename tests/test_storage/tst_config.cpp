#include "storage/config.h"

#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

using namespace lk;
using namespace lk::storage;

class ConfigTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAreAvailable();
    void valuesSurviveRoundTrip();
};

void ConfigTest::defaultsAreAvailable()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    AppConfig config(directory.filePath(QStringLiteral("lebender-kalender.ini")));

    QCOMPARE(config.minimumBlockMinutes(), 60);
    QCOMPARE(config.bufferWarningThreshold(), 0.0);
    QCOMPARE(config.workingTimes().size(), 5);
    QCOMPARE(config.workingTimes().first().begin, QTime(8, 0));
    QCOMPARE(config.workingTimes().first().end, QTime(17, 0));
    QCOMPARE(config.database().schema, QStringLiteral("lebender_kalender"));
    QVERIFY(AppConfig::defaultConfigPath().endsWith(QStringLiteral("LebenderKalender/lebender-kalender.ini")));
}

void ConfigTest::valuesSurviveRoundTrip()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("lebender-kalender.ini"));
    AppConfig config(path);

    DatabaseConfig database;
    database.host = QStringLiteral("db.example.test");
    database.port = 3307;
    database.schema = QStringLiteral("kalender_test");
    database.user = QStringLiteral("testuser");
    config.setDatabase(database);
    config.setWorkingTimes({
        {0, 1, QTime(7, 30), QTime(16, 0)},
        {0, 6, QTime(9, 0), QTime(12, 0)}
    });
    config.setMinimumBlockMinutes(30);
    config.setBufferWarningThreshold(1.5);
    config.sync();

    QVERIFY(QFileInfo::exists(path));
    AppConfig read(path);
    QCOMPARE(read.database().host, database.host);
    QCOMPARE(read.database().port, 3307);
    QCOMPARE(read.database().schema, database.schema);
    QCOMPARE(read.database().user, database.user);
    QVERIFY(read.database().password.isEmpty());
    QCOMPARE(read.minimumBlockMinutes(), 30);
    QCOMPARE(read.bufferWarningThreshold(), 1.5);
    QCOMPARE(read.workingTimes().size(), 2);
    QCOMPARE(read.workingTimes().at(0).weekday, 1);
    QCOMPARE(read.workingTimes().at(0).begin, QTime(7, 30));
    QCOMPARE(read.workingTimes().at(1).weekday, 6);
}

QTEST_GUILESS_MAIN(ConfigTest)
#include "tst_config.moc"
