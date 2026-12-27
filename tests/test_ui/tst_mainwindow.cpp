#include "ui/calendar_view_widget.h"
#include "ui/mainwindow.h"

#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTest>

using namespace lk;
using namespace lk::planning;
using namespace lk::ui;

class MainWindowTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_201_mainWindowContainsRequiredAreas();
    void FA_201_calendarViewSwitchesAndDisplaysItems();
};

void MainWindowTest::FA_201_mainWindowContainsRequiredAreas()
{
    MainWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.findChild<QListWidget *>(QStringLiteral("projectList")) != nullptr);
    QVERIFY(window.findChild<CalendarViewWidget *>(QStringLiteral("calendarWidget")) != nullptr);
    QVERIFY(window.findChild<QTableWidget *>(QStringLiteral("comparisonTable")) != nullptr);
    QVERIFY(window.findChild<QTableWidget *>(QStringLiteral("bufferLogTable")) != nullptr);
    QVERIFY(window.findChild<QTableWidget *>(QStringLiteral("eventLogTable")) != nullptr);
    QVERIFY(window.findChild<QComboBox *>(QStringLiteral("timerActivityCombo")) != nullptr);
    QVERIFY(window.findChild<QPushButton *>(QStringLiteral("timerToggleButton")) != nullptr);
    QVERIFY(window.findChild<QLabel *>(QStringLiteral("timerElapsedLabel")) != nullptr);
    QVERIFY(window.findChild<QLabel *>(QStringLiteral("todaySumLabel")) != nullptr);
    QVERIFY(window.findChild<QAction *>(QStringLiteral("planProjectAction")) != nullptr);
    QVERIFY(window.findChild<QAction *>(QStringLiteral("exportLogAction")) != nullptr);

    QStringList menuTitles;
    for (QAction *action : window.menuBar()->actions()) {
        menuTitles.append(action->text());
    }
    QVERIFY(menuTitles.contains(QStringLiteral("Projekt")));
    QVERIFY(menuTitles.contains(QStringLiteral("Ansicht")));
    QVERIFY(menuTitles.contains(QStringLiteral("Termine")));
    QVERIFY(menuTitles.contains(QStringLiteral("Export")));
    QVERIFY(menuTitles.contains(QStringLiteral("Hilfe")));
}

void MainWindowTest::FA_201_calendarViewSwitchesAndDisplaysItems()
{
    CalendarViewWidget widget;
    QCOMPARE(widget.view(), CalendarView::Week);
    QSignalSpy changedSpy(&widget, &CalendarViewWidget::changed);
    widget.setView(CalendarView::Month);
    widget.setDate(QDate(2027, 1, 6));
    QCOMPARE(widget.view(), CalendarView::Month);
    QCOMPARE(widget.date(), QDate(2027, 1, 6));
    QVERIFY(changedSpy.count() >= 2);

    CalendarItem item;
    item.kind = CalendarItemKind::Block;
    item.id = 1;
    item.title = QStringLiteral("Projekt: Tätigkeit");
    item.begin = QDateTime(QDate(2027, 1, 6), QTime(8, 0));
    item.end = QDateTime(QDate(2027, 1, 6), QTime(9, 0));
    widget.setItems({item});
    auto *table = widget.findChild<QTableWidget *>(QStringLiteral("calendarTable"));
    QVERIFY(table != nullptr);
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(table->item(0, 4)->text(), item.title);
}

QTEST_MAIN(MainWindowTest)
#include "tst_mainwindow.moc"
