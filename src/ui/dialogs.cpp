#include "ui/dialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace lk::ui {
namespace {

QDialogButtonBox *createButtonBox(QDialog *dialog, const QString &acceptText = QStringLiteral("OK"))
{
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(acceptText);
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Abbrechen"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    return buttons;
}

void fillActivities(QComboBox *combo, const QList<Activity> &activities, const QList<Project> &projects)
{
    QHash<Id, QString> projectNames;
    for (const Project &project : projects) {
        projectNames.insert(project.id, project.name);
    }
    combo->clear();
    for (const Activity &activity : activities) {
        const QString projectName = projectNames.value(activity.projectId);
        const QString label = projectName.isEmpty() ? activity.name
                                                    : QStringLiteral("%1: %2").arg(projectName, activity.name);
        combo->addItem(label, activity.id);
    }
}

void showValidation(QWidget *parent, const QString &message)
{
    QMessageBox::warning(parent, QStringLiteral("Eingabe prüfen"), message);
}

}

BufferWarningDialog::BufferWarningDialog(double bufferHours, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Pufferwarnung"));
    setModal(true);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Der berechnete Puffer beträgt %1 Stunden. Bei null Stunden ist der Endtermin ohne Reserve fixiert.")
                                     .arg(bufferHours), this));
    auto *buttons = new QDialogButtonBox(this);
    QPushButton *fix = buttons->addButton(QStringLiteral("Trotzdem fixieren"), QDialogButtonBox::ActionRole);
    QPushButton *recalculate = buttons->addButton(QStringLiteral("Neu berechnen mit Vorschlag"), QDialogButtonBox::ActionRole);
    QPushButton *cancel = buttons->addButton(QStringLiteral("Abbrechen"), QDialogButtonBox::RejectRole);
    fix->setObjectName(QStringLiteral("fixAnywayButton"));
    recalculate->setObjectName(QStringLiteral("recalculateButton"));
    cancel->setObjectName(QStringLiteral("cancelButton"));
    connect(fix, &QPushButton::clicked, this, [this]() {
        m_choice = Choice::FixAnyway;
        accept();
    });
    connect(recalculate, &QPushButton::clicked, this, [this]() {
        m_choice = Choice::Recalculate;
        accept();
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);
}

BufferWarningDialog::Choice BufferWarningDialog::choice() const
{
    return m_choice;
}

DeadlineWarningDialog::DeadlineWarningDialog(const QDate &suggestion, QWidget *parent)
    : QDialog(parent), m_suggestion(suggestion), m_ownDate(new QDateEdit(suggestion, this))
{
    setWindowTitle(QStringLiteral("Endtermin nicht haltbar"));
    setModal(true);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Der spätest zulässige Endtermin kann nicht eingehalten werden."), this));
    layout->addWidget(new QLabel(QStringLiteral("Vorschlag: %1").arg(suggestion.toString(QStringLiteral("dd.MM.yyyy"))), this));
    auto *form = new QFormLayout;
    m_ownDate->setCalendarPopup(true);
    m_ownDate->setObjectName(QStringLiteral("ownDateEdit"));
    form->addRow(QStringLiteral("Eigener Termin"), m_ownDate);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(this);
    QPushButton *use = buttons->addButton(QStringLiteral("Vorschlag übernehmen"), QDialogButtonBox::ActionRole);
    QPushButton *own = buttons->addButton(QStringLiteral("Eigenen Termin wählen"), QDialogButtonBox::ActionRole);
    QPushButton *cancel = buttons->addButton(QStringLiteral("Abbrechen"), QDialogButtonBox::RejectRole);
    use->setObjectName(QStringLiteral("useSuggestionButton"));
    own->setObjectName(QStringLiteral("chooseOwnButton"));
    connect(use, &QPushButton::clicked, this, [this]() {
        m_choice = Choice::UseSuggestion;
        accept();
    });
    connect(own, &QPushButton::clicked, this, [this]() {
        m_choice = Choice::ChooseOwn;
        accept();
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);
}

DeadlineWarningDialog::Choice DeadlineWarningDialog::choice() const
{
    return m_choice;
}

QDate DeadlineWarningDialog::selectedDate() const
{
    return m_choice == Choice::UseSuggestion ? m_suggestion : m_ownDate->date();
}

PreviewDialog::PreviewDialog(const QList<Block> &blocks, QWidget *parent)
    : QDialog(parent), m_table(new QTableWidget(this))
{
    setWindowTitle(QStringLiteral("Belegungsvorschau"));
    setModal(true);
    resize(850, 400);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Prüfen Sie die berechneten Blöcke vor der endgültigen Übernahme."), this));
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("Datum"), QStringLiteral("Uhrzeit"),
                                        QStringLiteral("Dauer"), QStringLiteral("Tätigkeit")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table);
    layout->addWidget(createButtonBox(this, QStringLiteral("Übernehmen")));
    setBlocks(blocks);
}

void PreviewDialog::setBlocks(const QList<Block> &blocks)
{
    m_table->setRowCount(blocks.size());
    for (qsizetype row = 0; row < blocks.size(); ++row) {
        const Block &block = blocks.at(row);
        const QString activity = block.activityName.isEmpty() ? QStringLiteral("Tätigkeit %1").arg(block.activityId)
                                                              : block.activityName;
        m_table->setItem(row, 0, new QTableWidgetItem(block.begin.toString(QStringLiteral("dd.MM.yyyy"))));
        m_table->setItem(row, 1, new QTableWidgetItem(QStringLiteral("%1–%2")
                                                          .arg(block.begin.toString(QStringLiteral("HH:mm")),
                                                               block.end.toString(QStringLiteral("HH:mm")))));
        m_table->setItem(row, 2, new QTableWidgetItem(QStringLiteral("%1 h")
                                                          .arg(QString::number(block.durationMinutes() / 60.0, 'f', 2))));
        m_table->setItem(row, 3, new QTableWidgetItem(activity));
    }
}

ProjectDialog::ProjectDialog(QWidget *parent)
    : QDialog(parent), m_name(new QLineEdit(this)), m_duration(new QDoubleSpinBox(this)),
      m_latestEnd(new QDateEdit(QDate::currentDate().addDays(7), this)), m_activityList(new QListWidget(this)),
      m_activityName(new QLineEdit(this)), m_activityHours(new QDoubleSpinBox(this))
{
    setWindowTitle(QStringLiteral("Projekteigenschaften"));
    resize(600, 500);
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_name->setObjectName(QStringLiteral("projectNameEdit"));
    m_duration->setObjectName(QStringLiteral("projectDurationSpin"));
    m_duration->setRange(0.25, 100000.0);
    m_duration->setDecimals(2);
    m_duration->setValue(8.0);
    m_latestEnd->setObjectName(QStringLiteral("projectLatestEndEdit"));
    m_latestEnd->setCalendarPopup(true);
    m_activityList->setObjectName(QStringLiteral("projectActivityList"));
    m_activityName->setObjectName(QStringLiteral("activityNameEdit"));
    m_activityHours->setObjectName(QStringLiteral("activityHoursSpin"));
    form->addRow(QStringLiteral("Name"), m_name);
    form->addRow(QStringLiteral("Dauer in Stunden"), m_duration);
    form->addRow(QStringLiteral("Spätester Endtermin"), m_latestEnd);
    layout->addLayout(form);
    layout->addWidget(new QLabel(QStringLiteral("Tätigkeiten"), this));
    layout->addWidget(m_activityList);
    auto *activityLayout = new QHBoxLayout;
    m_activityHours->setRange(0.25, 100000.0);
    m_activityHours->setDecimals(2);
    m_activityHours->setValue(1.0);
    auto *addButton = new QPushButton(QStringLiteral("Tätigkeit hinzufügen"), this);
    addButton->setObjectName(QStringLiteral("addActivityButton"));
    activityLayout->addWidget(m_activityName);
    activityLayout->addWidget(m_activityHours);
    activityLayout->addWidget(addButton);
    layout->addLayout(activityLayout);
    layout->addWidget(createButtonBox(this));
    connect(addButton, &QPushButton::clicked, this, [this]() {
        const QString name = m_activityName->text().trimmed();
        if (name.isEmpty() || m_activityHours->value() <= 0.0) {
            showValidation(this, QStringLiteral("Geben Sie einen Tätigkeitsnamen und eine positive Stundenzahl ein."));
            return;
        }
        auto *item = new QListWidgetItem(QStringLiteral("%1 (%2 h)").arg(name).arg(m_activityHours->value()));
        item->setData(Qt::UserRole, 0);
        item->setData(Qt::UserRole + 1, m_activityHours->value());
        m_activityList->addItem(item);
        m_activityName->clear();
    });
}

void ProjectDialog::setProject(const Project &project, const QList<Activity> &activities)
{
    m_project = project;
    m_name->setText(project.name);
    m_duration->setValue(project.durationHours);
    if (project.latestEnd.isValid()) {
        m_latestEnd->setDate(project.latestEnd);
    }
    m_activityList->clear();
    for (const Activity &activity : activities) {
        auto *item = new QListWidgetItem(QStringLiteral("%1 (%2 h)").arg(activity.name).arg(activity.plannedHours));
        item->setData(Qt::UserRole, activity.id);
        item->setData(Qt::UserRole + 1, activity.plannedHours);
        m_activityList->addItem(item);
    }
}

Project ProjectDialog::project() const
{
    Project result = m_project;
    result.name = m_name->text().trimmed();
    result.durationHours = m_duration->value();
    result.latestEnd = m_latestEnd->date();
    return result;
}

QList<Activity> ProjectDialog::activities() const
{
    QList<Activity> result;
    for (int row = 0; row < m_activityList->count(); ++row) {
        const QListWidgetItem *item = m_activityList->item(row);
        Activity activity;
        activity.id = item->data(Qt::UserRole).toInt();
        activity.projectId = m_project.id;
        activity.name = item->text().section(QStringLiteral(" ("), 0, 0);
        activity.plannedHours = item->data(Qt::UserRole + 1).toDouble();
        result.append(activity);
    }
    return result;
}

void ProjectDialog::accept()
{
    if (m_name->text().trimmed().isEmpty() || m_duration->value() <= 0.0 || !m_latestEnd->date().isValid()) {
        showValidation(this, QStringLiteral("Projektname, positive Dauer und gültiger Endtermin sind erforderlich."));
        return;
    }
    QDialog::accept();
}

AbsenceDialog::AbsenceDialog(QWidget *parent)
    : QDialog(parent), m_type(new QComboBox(this)),
      m_from(new QDateTimeEdit(QDateTime::currentDateTime(), this)),
      m_to(new QDateTimeEdit(QDateTime::currentDateTime().addDays(1), this))
{
    setWindowTitle(QStringLiteral("Abwesenheit"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_type->addItem(QStringLiteral("Urlaub"), static_cast<int>(AbsenceType::Urlaub));
    m_type->addItem(QStringLiteral("Feiertag"), static_cast<int>(AbsenceType::Feiertag));
    m_type->addItem(QStringLiteral("Sonstige"), static_cast<int>(AbsenceType::Sonstige));
    m_from->setCalendarPopup(true);
    m_to->setCalendarPopup(true);
    form->addRow(QStringLiteral("Art"), m_type);
    form->addRow(QStringLiteral("Von"), m_from);
    form->addRow(QStringLiteral("Bis"), m_to);
    layout->addLayout(form);
    layout->addWidget(createButtonBox(this));
}

void AbsenceDialog::setAbsence(const Absence &absence)
{
    m_absenceId = absence.id;
    m_type->setCurrentIndex(m_type->findData(static_cast<int>(absence.type)));
    m_from->setDateTime(absence.from);
    m_to->setDateTime(absence.to);
}

Absence AbsenceDialog::absence() const
{
    Absence result;
    result.id = m_absenceId;
    result.type = static_cast<AbsenceType>(m_type->currentData().toInt());
    result.from = m_from->dateTime();
    result.to = m_to->dateTime();
    return result;
}

void AbsenceDialog::accept()
{
    if (m_to->dateTime() <= m_from->dateTime()) {
        showValidation(this, QStringLiteral("Das Ende der Abwesenheit muss nach ihrem Beginn liegen."));
        return;
    }
    QDialog::accept();
}

SeriesDialog::SeriesDialog(QWidget *parent)
    : QDialog(parent), m_unit(new QComboBox(this)), m_interval(new QSpinBox(this)), m_count(new QSpinBox(this)),
      m_useUntil(new QCheckBox(QStringLiteral("Enddatum verwenden"), this)),
      m_until(new QDateEdit(QDate::currentDate().addMonths(1), this))
{
    setWindowTitle(QStringLiteral("Serientermin"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_unit->addItem(QStringLiteral("Täglich"), static_cast<int>(planning::RepeatUnit::Daily));
    m_unit->addItem(QStringLiteral("Wöchentlich"), static_cast<int>(planning::RepeatUnit::Weekly));
    m_unit->addItem(QStringLiteral("Monatlich"), static_cast<int>(planning::RepeatUnit::Monthly));
    m_unit->addItem(QStringLiteral("Jährlich"), static_cast<int>(planning::RepeatUnit::Yearly));
    m_interval->setRange(1, 1000);
    m_count->setRange(0, 10000);
    m_count->setValue(1);
    m_count->setSpecialValueText(QStringLiteral("Nur Enddatum"));
    m_until->setCalendarPopup(true);
    m_until->setEnabled(false);
    form->addRow(QStringLiteral("Wiederholung"), m_unit);
    form->addRow(QStringLiteral("Intervall"), m_interval);
    form->addRow(QStringLiteral("Anzahl"), m_count);
    form->addRow(m_useUntil);
    form->addRow(QStringLiteral("Enddatum"), m_until);
    layout->addLayout(form);
    layout->addWidget(createButtonBox(this));
    connect(m_useUntil, &QCheckBox::toggled, m_until, &QWidget::setEnabled);
}

void SeriesDialog::setRule(const planning::SeriesRule &rule)
{
    m_unit->setCurrentIndex(m_unit->findData(static_cast<int>(rule.unit)));
    m_interval->setValue(rule.interval);
    m_count->setValue(rule.count);
    m_useUntil->setChecked(rule.until.has_value());
    if (rule.until.has_value()) {
        m_until->setDate(*rule.until);
    }
}

planning::SeriesRule SeriesDialog::rule() const
{
    planning::SeriesRule result;
    result.unit = static_cast<planning::RepeatUnit>(m_unit->currentData().toInt());
    result.interval = m_interval->value();
    result.count = m_count->value();
    if (m_useUntil->isChecked()) {
        result.until = m_until->date();
    }
    return result;
}

BlockDialog::BlockDialog(QWidget *parent)
    : QDialog(parent), m_activity(new QComboBox(this)),
      m_begin(new QDateTimeEdit(QDateTime::currentDateTime(), this)),
      m_end(new QDateTimeEdit(QDateTime::currentDateTime().addSecs(3600), this)),
      m_type(new QComboBox(this)), m_fixed(new QCheckBox(QStringLiteral("Fixieren"), this))
{
    setWindowTitle(QStringLiteral("Kalenderblock"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_begin->setCalendarPopup(true);
    m_end->setCalendarPopup(true);
    m_type->addItem(QStringLiteral("Geplant"), static_cast<int>(BlockType::Geplant));
    m_type->addItem(QStringLiteral("Erfasst"), static_cast<int>(BlockType::Erfasst));
    m_fixed->setChecked(true);
    form->addRow(QStringLiteral("Tätigkeit"), m_activity);
    form->addRow(QStringLiteral("Beginn"), m_begin);
    form->addRow(QStringLiteral("Ende"), m_end);
    form->addRow(QStringLiteral("Typ"), m_type);
    form->addRow(m_fixed);
    layout->addLayout(form);
    layout->addWidget(createButtonBox(this));
}

void BlockDialog::setActivities(const QList<Activity> &activities, const QList<Project> &projects)
{
    fillActivities(m_activity, activities, projects);
}

void BlockDialog::setBlock(const Block &block)
{
    m_block = block;
    m_activity->setCurrentIndex(m_activity->findData(block.activityId));
    m_begin->setDateTime(block.begin);
    m_end->setDateTime(block.end);
    m_type->setCurrentIndex(m_type->findData(static_cast<int>(block.type)));
    m_fixed->setChecked(block.fixed);
}

Block BlockDialog::block() const
{
    Block result = m_block;
    result.activityId = m_activity->currentData().toInt();
    result.begin = m_begin->dateTime();
    result.end = m_end->dateTime();
    result.type = static_cast<BlockType>(m_type->currentData().toInt());
    result.fixed = m_fixed->isChecked();
    return result;
}

void BlockDialog::accept()
{
    if (m_activity->currentData().toInt() <= 0 || m_end->dateTime() <= m_begin->dateTime()) {
        showValidation(this, QStringLiteral("Wählen Sie eine Tätigkeit und ein Ende nach dem Beginn."));
        return;
    }
    QDialog::accept();
}

ManualTimeDialog::ManualTimeDialog(QWidget *parent)
    : QDialog(parent), m_activity(new QComboBox(this)),
      m_begin(new QDateTimeEdit(QDateTime::currentDateTime().addSecs(-3600), this)),
      m_end(new QDateTimeEdit(QDateTime::currentDateTime(), this))
{
    setWindowTitle(QStringLiteral("Manuelle Zeiteingabe"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_begin->setCalendarPopup(true);
    m_end->setCalendarPopup(true);
    form->addRow(QStringLiteral("Tätigkeit"), m_activity);
    form->addRow(QStringLiteral("Beginn"), m_begin);
    form->addRow(QStringLiteral("Ende"), m_end);
    layout->addLayout(form);
    layout->addWidget(createButtonBox(this));
}

void ManualTimeDialog::setActivities(const QList<Activity> &activities, const QList<Project> &projects)
{
    fillActivities(m_activity, activities, projects);
}

TimeEntry ManualTimeDialog::timeEntry() const
{
    TimeEntry result;
    result.activityId = m_activity->currentData().toInt();
    result.type = TimeEntryType::Manuell;
    result.begin = m_begin->dateTime();
    result.end = m_end->dateTime();
    return result;
}

void ManualTimeDialog::accept()
{
    if (m_activity->currentData().toInt() <= 0 || m_end->dateTime() <= m_begin->dateTime()) {
        showValidation(this, QStringLiteral("Wählen Sie eine Tätigkeit und ein Ende nach dem Beginn."));
        return;
    }
    QDialog::accept();
}

ExportDialog::ExportDialog(QWidget *parent)
    : QDialog(parent), m_scope(new QComboBox(this)), m_project(new QComboBox(this)),
      m_from(new QDateEdit(QDate::currentDate(), this)), m_to(new QDateEdit(QDate::currentDate().addDays(30), this))
{
    setWindowTitle(QStringLiteral("ICS-Export"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_scope->addItem(QStringLiteral("Ausgewähltes Projekt"), static_cast<int>(Scope::SelectedProject));
    m_scope->addItem(QStringLiteral("Zeitraum"), static_cast<int>(Scope::Period));
    m_scope->addItem(QStringLiteral("Alle fixierten Blöcke"), static_cast<int>(Scope::All));
    m_from->setCalendarPopup(true);
    m_to->setCalendarPopup(true);
    form->addRow(QStringLiteral("Umfang"), m_scope);
    form->addRow(QStringLiteral("Projekt"), m_project);
    form->addRow(QStringLiteral("Von"), m_from);
    form->addRow(QStringLiteral("Bis"), m_to);
    layout->addLayout(form);
    layout->addWidget(createButtonBox(this, QStringLiteral("Datei wählen")));
}

void ExportDialog::setProjects(const QList<Project> &projects, Id selectedProjectId)
{
    m_project->clear();
    for (const Project &project : projects) {
        m_project->addItem(project.name, project.id);
    }
    const int index = m_project->findData(selectedProjectId);
    if (index >= 0) {
        m_project->setCurrentIndex(index);
    }
}

ExportDialog::Scope ExportDialog::scope() const
{
    return static_cast<Scope>(m_scope->currentData().toInt());
}

std::optional<Id> ExportDialog::projectId() const
{
    if (scope() != Scope::SelectedProject) {
        return std::nullopt;
    }
    return m_project->currentData().toInt();
}

QDate ExportDialog::from() const
{
    return m_from->date();
}

QDate ExportDialog::to() const
{
    return m_to->date();
}

void ExportDialog::accept()
{
    if (scope() == Scope::SelectedProject && m_project->currentData().toInt() <= 0) {
        showValidation(this, QStringLiteral("Wählen Sie ein Projekt für den Export."));
        return;
    }
    if (scope() == Scope::Period && m_from->date() > m_to->date()) {
        showValidation(this, QStringLiteral("Der Export-Zeitraum muss mit dem Von-Datum beginnen und darf nicht umgedreht sein."));
        return;
    }
    QDialog::accept();
}

}
