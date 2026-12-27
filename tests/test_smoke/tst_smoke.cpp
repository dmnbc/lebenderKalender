#include "ui/mainwindow.h"

#include <QTest>
#include <mysql.h>

class SmokeTest : public QObject
{
    Q_OBJECT

private slots:
    void mainWindowStarts();
    void mariaDbConnectorIsLinked();
};

void SmokeTest::mainWindowStarts()
{
    MainWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QCOMPARE(window.windowTitle(), QStringLiteral("Lebender Kalender"));
    QVERIFY(window.centralWidget() != nullptr);
}

void SmokeTest::mariaDbConnectorIsLinked()
{
    QVERIFY(mysql_get_client_version() > 0);
}

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
