#include "logging/log_export.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace lk;
using namespace lk::logging;

class LogExportTest : public QObject
{
    Q_OBJECT

private slots:
    void NF_101_textContainsBothProtocols();
    void NF_101_textFileIsWritten();
};

void LogExportTest::NF_101_textContainsBothProtocols()
{
    BufferLog buffer;
    buffer.projectId = 7;
    buffer.timestamp = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    buffer.durationHours = 20.0;
    buffer.latestEnd = QDate(2027, 1, 8);
    buffer.calculatedEnd = QDateTime(QDate(2027, 1, 6), QTime(12, 0));
    buffer.bufferHours = 2.25;
    EventLog event;
    event.timestamp = buffer.timestamp;
    event.source = QStringLiteral("Planung");
    event.event = QStringLiteral("Warnung");
    event.detail = QStringLiteral("Erste Zeile\nZweite Zeile");

    const QByteArray content = logText({buffer}, {event});
    QVERIFY(content.contains("Pufferprotokoll\r\n"));
    QVERIFY(content.contains("Projekt 7"));
    QVERIFY(content.contains("Puffer 2.25 h"));
    QVERIFY(content.contains("Ereignisprotokoll\r\n"));
    QVERIFY(content.contains("Erste Zeile Zweite Zeile"));
    QVERIFY(!content.contains("Erste Zeile\nZweite Zeile"));
}

void LogExportTest::NF_101_textFileIsWritten()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("protokoll.txt"));
    EventLog event;
    event.timestamp = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    event.source = QStringLiteral("Test");
    event.event = QStringLiteral("E1");
    event.detail = QStringLiteral("Start");
    QString error;
    QVERIFY2(writeLogText(path, {}, {event}, &error), qPrintable(error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(file.readAll().contains("E1 | Start"));
}

QTEST_GUILESS_MAIN(LogExportTest)
#include "tst_log_export.moc"
