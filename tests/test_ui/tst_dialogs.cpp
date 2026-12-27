#include "ui/dialogs.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QTest>

using namespace lk;
using namespace lk::ui;

class DialogTest : public QObject
{
    Q_OBJECT

private slots:
    void FA_310_bufferWarningChoices();
    void FA_311_deadlineWarningChoices();
    void FA_312_previewShowsBlocksBeforeAcceptance();
    void projectDialogPreservesFieldsAndAddsActivities();
    void absenceDialogRoundTrip();
    void FA_202_seriesDialogRoundTrip();
    void additionalInputDialogsProvideDomainValues();
};

void DialogTest::FA_310_bufferWarningChoices()
{
    BufferWarningDialog fixDialog(0.0);
    QVERIFY(fixDialog.isModal());
    fixDialog.findChild<QPushButton *>(QStringLiteral("fixAnywayButton"))->click();
    QVERIFY(fixDialog.choice() == BufferWarningDialog::Choice::FixAnyway);
    QCOMPARE(fixDialog.result(), QDialog::Accepted);

    BufferWarningDialog recalculateDialog(0.0);
    recalculateDialog.findChild<QPushButton *>(QStringLiteral("recalculateButton"))->click();
    QVERIFY(recalculateDialog.choice() == BufferWarningDialog::Choice::Recalculate);
}

void DialogTest::FA_311_deadlineWarningChoices()
{
    const QDate suggestion(2027, 2, 1);
    DeadlineWarningDialog suggestionDialog(suggestion);
    QVERIFY(suggestionDialog.isModal());
    suggestionDialog.findChild<QPushButton *>(QStringLiteral("useSuggestionButton"))->click();
    QVERIFY(suggestionDialog.choice() == DeadlineWarningDialog::Choice::UseSuggestion);
    QCOMPARE(suggestionDialog.selectedDate(), suggestion);

    DeadlineWarningDialog ownDialog(suggestion);
    const QDate own(2027, 2, 15);
    ownDialog.findChild<QDateEdit *>(QStringLiteral("ownDateEdit"))->setDate(own);
    ownDialog.findChild<QPushButton *>(QStringLiteral("chooseOwnButton"))->click();
    QVERIFY(ownDialog.choice() == DeadlineWarningDialog::Choice::ChooseOwn);
    QCOMPARE(ownDialog.selectedDate(), own);
}

void DialogTest::FA_312_previewShowsBlocksBeforeAcceptance()
{
    Block block;
    block.activityId = 11;
    block.activityName = QStringLiteral("Konzeption");
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(10, 0));
    PreviewDialog dialog({block});
    QVERIFY(dialog.isModal());
    auto *table = dialog.findChild<QTableWidget *>();
    QVERIFY(table != nullptr);
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(table->horizontalHeaderItem(0)->text(), QStringLiteral("Datum"));
    QCOMPARE(table->item(0, 3)->text(), QStringLiteral("Konzeption"));
    QCOMPARE(dialog.result(), 0);
    dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
    QCOMPARE(dialog.result(), QDialog::Accepted);
}

void DialogTest::projectDialogPreservesFieldsAndAddsActivities()
{
    Project project;
    project.id = 7;
    project.name = QStringLiteral("Bestand");
    project.durationHours = 12.0;
    project.latestEnd = QDate(2027, 1, 31);
    project.status = ProjectStatus::Aktiv;
    project.createdAt = QDateTime(QDate(2027, 1, 1), QTime(8, 0));
    Activity existing;
    existing.id = 3;
    existing.projectId = 7;
    existing.name = QStringLiteral("Analyse");
    existing.plannedHours = 2.0;

    ProjectDialog dialog;
    dialog.setProject(project, {existing});
    dialog.findChild<QLineEdit *>(QStringLiteral("projectNameEdit"))->setText(QStringLiteral("Neu"));
    dialog.findChild<QLineEdit *>(QStringLiteral("activityNameEdit"))->setText(QStringLiteral("Umsetzung"));
    dialog.findChild<QDoubleSpinBox *>(QStringLiteral("activityHoursSpin"))->setValue(3.0);
    dialog.findChild<QPushButton *>(QStringLiteral("addActivityButton"))->click();

    const Project changed = dialog.project();
    QCOMPARE(changed.id, 7);
    QCOMPARE(changed.name, QStringLiteral("Neu"));
    QVERIFY(changed.status == ProjectStatus::Aktiv);
    QCOMPARE(changed.createdAt, project.createdAt);
    const QList<Activity> activities = dialog.activities();
    QCOMPARE(activities.size(), 2);
    QCOMPARE(activities.at(1).name, QStringLiteral("Umsetzung"));
    QCOMPARE(activities.at(1).plannedHours, 3.0);
    QCOMPARE(activities.at(1).projectId, 7);
}

void DialogTest::absenceDialogRoundTrip()
{
    Absence absence;
    absence.id = 9;
    absence.type = AbsenceType::Feiertag;
    absence.from = QDateTime(QDate(2027, 1, 4), QTime(0, 0));
    absence.to = QDateTime(QDate(2027, 1, 5), QTime(0, 0));
    AbsenceDialog dialog;
    dialog.setAbsence(absence);
    const Absence result = dialog.absence();
    QCOMPARE(result.id, 9);
    QVERIFY(result.type == AbsenceType::Feiertag);
    QCOMPARE(result.from, absence.from);
    QCOMPARE(result.to, absence.to);
}

void DialogTest::FA_202_seriesDialogRoundTrip()
{
    planning::SeriesRule rule;
    rule.unit = planning::RepeatUnit::Weekly;
    rule.interval = 2;
    rule.count = 0;
    rule.until = QDate(2027, 3, 1);
    SeriesDialog dialog;
    dialog.setRule(rule);
    const planning::SeriesRule result = dialog.rule();
    QVERIFY(result.unit == planning::RepeatUnit::Weekly);
    QCOMPARE(result.interval, 2);
    QCOMPARE(result.count, 0);
    QVERIFY(result.until.has_value());
    QCOMPARE(*result.until, *rule.until);
}

void DialogTest::additionalInputDialogsProvideDomainValues()
{
    Project project;
    project.id = 7;
    project.name = QStringLiteral("Projekt");
    Activity activity;
    activity.id = 11;
    activity.projectId = 7;
    activity.name = QStringLiteral("Tätigkeit");

    BlockDialog blockDialog;
    blockDialog.setActivities({activity}, {project});
    Block block;
    block.id = 5;
    block.projectId = 7;
    block.activityId = 11;
    block.begin = QDateTime(QDate(2027, 1, 4), QTime(8, 0));
    block.end = QDateTime(QDate(2027, 1, 4), QTime(9, 0));
    block.fixed = true;
    blockDialog.setBlock(block);
    QCOMPARE(blockDialog.block().projectId, 7);
    QCOMPARE(blockDialog.block().activityId, 11);

    ManualTimeDialog manualDialog;
    manualDialog.setActivities({activity}, {project});
    QCOMPARE(manualDialog.timeEntry().activityId, 11);
    QVERIFY(manualDialog.timeEntry().type == TimeEntryType::Manuell);

    ExportDialog exportDialog;
    exportDialog.setProjects({project}, 7);
    QVERIFY(exportDialog.scope() == ExportDialog::Scope::SelectedProject);
    QVERIFY(exportDialog.projectId().has_value());
    QCOMPARE(*exportDialog.projectId(), 7);
}

QTEST_MAIN(DialogTest)
#include "tst_dialogs.moc"
