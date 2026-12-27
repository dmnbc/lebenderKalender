#include "ics/ics_export.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace lk;
using namespace lk::ics;

class IcsTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_601_outputMatchesReference();
    void FA_601_uidIsStableAndUnfixedBlocksAreExcluded();
    void FA_601_textIsEscapedAndFolded();
    void FA_601_fileIsWrittenWithCrlf();
    void exportScopeFiltersProjectAndDates();

private:
    Block referenceBlock();
};

Block IcsTest::referenceBlock()
{
    Block block;
    block.id = 42;
    block.projectId = 7;
    block.activityId = 11;
    block.projectName = QStringLiteral("Projekt");
    block.activityName = QStringLiteral("Tätigkeit");
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    block.fixed = true;
    block.remainingHours = 7.5;
    block.bufferHours = 2.25;
    return block;
}

void IcsTest::FA_601_outputMatchesReference()
{
    const QDateTime timestamp(QDate(2027, 1, 4), QTime(7, 0));
    const QByteArray actual = exportCalendar({referenceBlock()}, timestamp);
    const QString referencePath = QFINDTESTDATA("tests/test_ics/reference.ics");
    QVERIFY(!referencePath.isEmpty());
    QFile file(referencePath);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray expected = file.readAll();
    QCOMPARE(actual, expected);
}

void IcsTest::FA_601_uidIsStableAndUnfixedBlocksAreExcluded()
{
    Block block = referenceBlock();
    const QDateTime timestamp(QDate(2027, 1, 4), QTime(7, 0));
    const QByteArray first = exportCalendar({block}, timestamp);
    const QByteArray second = exportCalendar({block}, timestamp.addSecs(60));
    QCOMPARE(first.count("UID:block-42@lebender-kalender.local"), 1);
    QCOMPARE(second.count("UID:block-42@lebender-kalender.local"), 1);
    QVERIFY(first != second);

    block.fixed = false;
    const QByteArray withoutFixed = exportCalendar({block}, timestamp);
    QVERIFY(!withoutFixed.contains("BEGIN:VEVENT"));
}

void IcsTest::FA_601_textIsEscapedAndFolded()
{
    Block block = referenceBlock();
    block.projectName = QStringLiteral("Projekt, A; \\ mit einer sehr langen Beschreibung für die UTF-8-Zeilenfaltung");
    block.activityName = QStringLiteral("Erste Zeile\nZweite Zeile mit Äußerst langem Text und 🚀");
    const QByteArray content = exportCalendar({block}, QDateTime(QDate(2027, 1, 4), QTime(7, 0)));
    QVERIFY(content.contains("\\,"));
    QVERIFY(content.contains("\\;"));
    QVERIFY(content.contains("\\\\"));
    QVERIFY(content.contains("\\n"));

    const QList<QByteArray> lines = content.split('\n');
    for (QByteArray line : lines) {
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        QVERIFY2(line.size() <= 75, qPrintable(QStringLiteral("Zeilenlänge %1").arg(line.size())));
    }
    QVERIFY(content.contains("\r\n "));
}

void IcsTest::FA_601_fileIsWrittenWithCrlf()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("kalender.ics"));
    QString error;
    QVERIFY2(writeCalendar(path, {referenceBlock()}, QDateTime(QDate(2027, 1, 4), QTime(7, 0)), &error),
             qPrintable(error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray content = file.readAll();
    QVERIFY(content.contains("\r\n"));
    QByteArray withoutCrlf = content;
    withoutCrlf.replace("\r\n", "");
    QVERIFY(!withoutCrlf.contains('\n'));
}

void IcsTest::exportScopeFiltersProjectAndDates()
{
    Block first = referenceBlock();
    Block second = first;
    second.id = 43;
    second.projectId = 8;
    second.begin = second.begin.addDays(10);
    second.end = second.end.addDays(10);
    Block proposed = first;
    proposed.id = 44;
    proposed.fixed = false;

    const QList<Block> selected = selectBlocks({first, second, proposed}, 7,
                                               QDate(2027, 1, 1), QDate(2027, 1, 31));
    QCOMPARE(selected.size(), 1);
    QCOMPARE(selected.first().id, 42);
}

QTEST_GUILESS_MAIN(IcsTest)
#include "tst_ics.moc"
