#include "ui/mainwindow.h"

#include "core/lifecycle.h"
#include "core/timekeeping.h"
#include "ics/ics_export.h"
#include "planning/engine.h"
#include "planning/schedule.h"
#include "storage/calendar_store.h"
#include "storage/log_store.h"
#include "storage/mapper.h"
#include "storage/monitor_service.h"
#include "storage/project_store.h"
#include "storage/time_store.h"
#include "ui/calendar_view_widget.h"
#include "ui/dialogs.h"

#include <QAction>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

using namespace lk;
using namespace lk::monitor;
using namespace lk::planning;
using namespace lk::storage;
using namespace lk::ui;

namespace {

void configureTable(QTableWidget *table, const QStringList &headers, const QString &objectName)
{
    table->setObjectName(objectName);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
}

QString projectStatusText(ProjectStatus status)
{
    return toString(status);
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_projectList(new QListWidget(this)), m_calendar(new CalendarViewWidget(this)),
      m_comparisonTable(new QTableWidget(this)), m_bufferLogTable(new QTableWidget(this)),
      m_eventLogTable(new QTableWidget(this)), m_timerActivity(new QComboBox(this)),
      m_timerButton(new QPushButton(QStringLiteral("Timer starten"), this)),
      m_timerElapsed(new QLabel(QStringLiteral("Kein Timer aktiv"), this)),
      m_todaySum(new QLabel(QStringLiteral("Heute: 0,00 h"), this)), m_clockTimer(new QTimer(this)),
      m_monitorTimer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("Lebender Kalender"));
    resize(1400, 900);

    auto *central = new QWidget(this);
    auto *outerLayout = new QVBoxLayout(central);
    auto *splitter = new QSplitter(central);
    m_projectList->setObjectName(QStringLiteral("projectList"));
    m_projectList->setMinimumWidth(240);
    m_calendar->setObjectName(QStringLiteral("calendarWidget"));
    configureTable(m_comparisonTable,
                   {QStringLiteral("Tätigkeit"), QStringLiteral("Geplant h"), QStringLiteral("Ist h"),
                    QStringLiteral("Differenz h")},
                   QStringLiteral("comparisonTable"));
    configureTable(m_bufferLogTable,
                   {QStringLiteral("Zeitstempel"), QStringLiteral("Projekt"), QStringLiteral("Dauer h"),
                    QStringLiteral("Endtermin"), QStringLiteral("Berechnetes Ende"), QStringLiteral("Puffer h")},
                   QStringLiteral("bufferLogTable"));
    configureTable(m_eventLogTable,
                   {QStringLiteral("Zeitstempel"), QStringLiteral("Quelle"), QStringLiteral("Ereignis"),
                    QStringLiteral("Detail")},
                   QStringLiteral("eventLogTable"));
    auto *tabs = new QTabWidget(splitter);
    tabs->addTab(m_comparisonTable, QStringLiteral("Soll-Ist"));
    tabs->addTab(m_bufferLogTable, QStringLiteral("Pufferprotokoll"));
    tabs->addTab(m_eventLogTable, QStringLiteral("Ereignisprotokoll"));
    splitter->addWidget(m_projectList);
    splitter->addWidget(m_calendar);
    splitter->addWidget(tabs);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    outerLayout->addWidget(splitter);

    auto *timerLayout = new QHBoxLayout;
    timerLayout->addWidget(new QLabel(QStringLiteral("Timer-Tätigkeit"), central));
    m_timerActivity->setObjectName(QStringLiteral("timerActivityCombo"));
    m_timerButton->setObjectName(QStringLiteral("timerToggleButton"));
    m_timerElapsed->setObjectName(QStringLiteral("timerElapsedLabel"));
    m_todaySum->setObjectName(QStringLiteral("todaySumLabel"));
    timerLayout->addWidget(m_timerActivity);
    timerLayout->addWidget(m_timerButton);
    timerLayout->addWidget(m_timerElapsed);
    timerLayout->addStretch();
    timerLayout->addWidget(m_todaySum);
    outerLayout->addLayout(timerLayout);
    setCentralWidget(central);

    QMenu *projectMenu = menuBar()->addMenu(QStringLiteral("Projekt"));
    QAction *newProject = projectMenu->addAction(QStringLiteral("Neu"));
    QAction *editProjectAction = projectMenu->addAction(QStringLiteral("Eigenschaften"));
    QAction *statusAction = projectMenu->addAction(QStringLiteral("Status ändern"));
    QAction *planAction = projectMenu->addAction(QStringLiteral("Projekt terminieren"));
    planAction->setObjectName(QStringLiteral("planProjectAction"));
    connect(newProject, &QAction::triggered, this, &MainWindow::createProject);
    connect(editProjectAction, &QAction::triggered, this, &MainWindow::editProject);
    connect(statusAction, &QAction::triggered, this, &MainWindow::changeProjectStatus);
    connect(planAction, &QAction::triggered, this, &MainWindow::planSelectedProject);

    QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("Ansicht"));
    QAction *dayAction = viewMenu->addAction(QStringLiteral("Tag"));
    QAction *weekAction = viewMenu->addAction(QStringLiteral("Woche"));
    QAction *monthAction = viewMenu->addAction(QStringLiteral("Monat"));
    viewMenu->addSeparator();
    QAction *refreshAction = viewMenu->addAction(QStringLiteral("Aktualisieren"));
    connect(dayAction, &QAction::triggered, this, [this]() {
        m_calendar->setView(CalendarView::Day);
        refreshCalendar();
    });
    connect(weekAction, &QAction::triggered, this, [this]() {
        m_calendar->setView(CalendarView::Week);
        refreshCalendar();
    });
    connect(monthAction, &QAction::triggered, this, [this]() {
        m_calendar->setView(CalendarView::Month);
        refreshCalendar();
    });
    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshAll);

    QMenu *appointmentMenu = menuBar()->addMenu(QStringLiteral("Termine"));
    QAction *blockAction = appointmentMenu->addAction(QStringLiteral("Termin neu"));
    QAction *seriesAction = appointmentMenu->addAction(QStringLiteral("Serientermin"));
    QAction *calendarTimeAction = appointmentMenu->addAction(QStringLiteral("Kalenderblock erfassen"));
    QAction *manualTimeAction = appointmentMenu->addAction(QStringLiteral("Manuelle Zeiteingabe"));
    QAction *absenceAction = appointmentMenu->addAction(QStringLiteral("Abwesenheit"));
    connect(blockAction, &QAction::triggered, this, &MainWindow::createBlock);
    connect(seriesAction, &QAction::triggered, this, &MainWindow::createSeries);
    connect(calendarTimeAction, &QAction::triggered, this, &MainWindow::captureCalendarBlock);
    connect(manualTimeAction, &QAction::triggered, this, &MainWindow::enterManualTime);
    connect(absenceAction, &QAction::triggered, this, &MainWindow::createAbsence);

    QMenu *exportMenu = menuBar()->addMenu(QStringLiteral("Export"));
    QAction *icsAction = exportMenu->addAction(QStringLiteral("ICS"));
    QAction *logAction = exportMenu->addAction(QStringLiteral("Protokoll als Text"));
    logAction->setObjectName(QStringLiteral("exportLogAction"));
    connect(icsAction, &QAction::triggered, this, &MainWindow::exportIcs);
    connect(logAction, &QAction::triggered, this, &MainWindow::exportLog);
    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("Hilfe"));
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("Über Lebender Kalender"));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, QStringLiteral("Über Lebender Kalender"),
                           QStringLiteral("Lebender Kalender\nZeiterfassung, Vorausplanung und automatische Projektterminierung für einen Anwender."));
    });

    connect(m_projectList, &QListWidget::currentRowChanged, this, [this](int) {
        refreshComparison();
    });
    connect(m_calendar, &CalendarViewWidget::changed, this, &MainWindow::refreshCalendar);
    connect(m_timerButton, &QPushButton::clicked, this, &MainWindow::toggleTimer);
    m_clockTimer->setInterval(1000);
    connect(m_clockTimer, &QTimer::timeout, this, &MainWindow::updateTimerDisplay);
    m_clockTimer->start();
    m_monitorTimer->setInterval(60000);
    connect(m_monitorTimer, &QTimer::timeout, this, [this]() {
        if (m_activeTimer.has_value()) {
            processMonitorEvent(MonitorEvent::TimerTick);
        }
    });
    m_monitorTimer->start();
}

void MainWindow::initialize(std::shared_ptr<Storage> storage, std::shared_ptr<AppConfig> config)
{
    m_storage = std::move(storage);
    m_config = std::move(config);
    refreshAll();
}

bool MainWindow::storageReady()
{
    if (m_storage && m_config) {
        return true;
    }
    showError(QStringLiteral("Datenbank nicht bereit"),
              QStringLiteral("Die Datenbankverbindung wurde noch nicht initialisiert. Prüfen Sie die INI-Konfiguration und starten Sie die Anwendung neu."));
    return false;
}

void MainWindow::showError(const QString &action, const QString &detail)
{
    QMessageBox::critical(this, action, detail);
}

void MainWindow::recordEvent(const QString &event, const QString &detail)
{
    if (!m_storage) {
        return;
    }
    EventLog log;
    log.timestamp = QDateTime::currentDateTime();
    log.source = QStringLiteral("Oberfläche");
    log.event = event;
    log.detail = detail;
    bool ok = false;
    if (m_storage->insert(Table::Ereignisprotokoll, toRecord(log), &ok) <= 0 || !ok) {
        showError(QStringLiteral("Protokollfehler"), m_storage->lastError());
    }
}

Id MainWindow::selectedProjectId() const
{
    const QListWidgetItem *item = m_projectList->currentItem();
    return item == nullptr ? 0 : item->data(Qt::UserRole).toInt();
}

QList<Project> MainWindow::projectData(bool *ok)
{
    if (!m_storage) {
        if (ok != nullptr) {
            *ok = false;
        }
        return {};
    }
    return ProjectStore(*m_storage).projects(ok);
}

QList<Activity> MainWindow::activityData(bool *ok)
{
    if (!m_storage) {
        if (ok != nullptr) {
            *ok = false;
        }
        return {};
    }
    const QList<QVariantMap> records = m_storage->list(Table::Taetigkeit, ok);
    if (ok != nullptr && !*ok) {
        return {};
    }
    QList<Activity> activities;
    for (const QVariantMap &record : records) {
        activities.append(activityFromRecord(record));
    }
    return activities;
}

void MainWindow::refreshAll()
{
    if (!m_storage || !m_config) {
        return;
    }
    refreshActivityCombo();
    refreshProjects();
    refreshCalendar();
    refreshComparison();
    refreshLogs();
    refreshTimerState();
}

void MainWindow::refreshCalendar()
{
    if (!m_storage) {
        return;
    }
    bool ok = false;
    const QList<Block> blocks = CalendarStore(*m_storage).blocks(&ok);
    if (!ok) {
        showError(QStringLiteral("Kalenderfehler"), m_storage->lastError());
        return;
    }
    const QList<TimeEntry> entries = TimeStore(*m_storage).entries(&ok);
    if (!ok) {
        showError(QStringLiteral("Kalenderfehler"), m_storage->lastError());
        return;
    }
    const QList<QVariantMap> absenceRecords = m_storage->list(Table::Abwesenheit, &ok);
    if (!ok) {
        showError(QStringLiteral("Kalenderfehler"), m_storage->lastError());
        return;
    }
    QList<Absence> absences;
    for (const QVariantMap &record : absenceRecords) {
        absences.append(absenceFromRecord(record));
    }
    m_calendar->setItems(calendarItems(m_calendar->view(), m_calendar->date(), blocks, entries, absences));
}

void MainWindow::refreshProjects()
{
    bool ok = false;
    const QList<Project> projects = projectData(&ok);
    if (!ok) {
        showError(QStringLiteral("Projektfehler"), m_storage->lastError());
        return;
    }
    const QList<Activity> activities = activityData(&ok);
    if (!ok) {
        showError(QStringLiteral("Projektfehler"), m_storage->lastError());
        return;
    }
    const QList<TimeEntry> entries = TimeStore(*m_storage).entries(&ok);
    if (!ok) {
        showError(QStringLiteral("Projektfehler"), m_storage->lastError());
        return;
    }
    const QList<QVariantMap> bufferRecords = m_storage->list(Table::Pufferprotokoll, &ok);
    if (!ok) {
        showError(QStringLiteral("Projektfehler"), m_storage->lastError());
        return;
    }

    const Id selected = selectedProjectId();
    m_projectList->clear();
    const QDateTime now = QDateTime::currentDateTime();
    for (const Project &project : projects) {
        double remaining = 0.0;
        for (const Activity &activity : activities) {
            if (activity.projectId == project.id) {
                remaining += std::max(0.0, activity.plannedHours - recordedHours(entries, activity.id, now));
            }
        }
        std::optional<BufferLog> latestBuffer;
        for (const QVariantMap &record : bufferRecords) {
            BufferLog buffer = bufferLogFromRecord(record);
            if (buffer.projectId == project.id
                && (!latestBuffer.has_value() || buffer.timestamp > latestBuffer->timestamp)) {
                latestBuffer = buffer;
            }
        }
        QString text = QStringLiteral("%1 [%2]\nRest: %3 h").arg(project.name, projectStatusText(project.status))
                           .arg(QString::number(remaining, 'f', 2));
        if (latestBuffer.has_value()) {
            text += QStringLiteral(" | Puffer: %1 h").arg(QString::number(latestBuffer->bufferHours, 'f', 2));
        }
        auto *item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, project.id);
        m_projectList->addItem(item);
        if (project.id == selected) {
            m_projectList->setCurrentItem(item);
        }
    }
    if (m_projectList->currentRow() < 0 && m_projectList->count() > 0) {
        m_projectList->setCurrentRow(0);
    }
}

void MainWindow::refreshComparison()
{
    m_comparisonTable->setRowCount(0);
    if (!m_storage) {
        return;
    }
    const Id projectId = selectedProjectId();
    if (projectId <= 0) {
        return;
    }
    bool ok = false;
    QList<Activity> activities;
    for (const Activity &activity : activityData(&ok)) {
        if (activity.projectId == projectId) {
            activities.append(activity);
        }
    }
    if (!ok) {
        showError(QStringLiteral("Soll-Ist-Fehler"), m_storage->lastError());
        return;
    }
    const QList<TimeEntry> entries = TimeStore(*m_storage).entries(&ok);
    if (!ok) {
        showError(QStringLiteral("Soll-Ist-Fehler"), m_storage->lastError());
        return;
    }
    const QList<TimeComparison> comparisons = comparePlannedActual(activities, entries, QDateTime::currentDateTime());
    m_comparisonTable->setRowCount(comparisons.size());
    for (qsizetype row = 0; row < comparisons.size(); ++row) {
        const TimeComparison &comparison = comparisons.at(row);
        m_comparisonTable->setItem(row, 0, new QTableWidgetItem(comparison.activityName));
        m_comparisonTable->setItem(row, 1, new QTableWidgetItem(QString::number(comparison.plannedHours, 'f', 2)));
        m_comparisonTable->setItem(row, 2, new QTableWidgetItem(QString::number(comparison.actualHours, 'f', 2)));
        m_comparisonTable->setItem(row, 3, new QTableWidgetItem(QString::number(comparison.differenceHours, 'f', 2)));
    }
}

void MainWindow::refreshLogs()
{
    if (!m_storage) {
        return;
    }
    bool ok = false;
    const QList<QVariantMap> bufferRecords = m_storage->list(Table::Pufferprotokoll, &ok);
    if (!ok) {
        showError(QStringLiteral("Protokollfehler"), m_storage->lastError());
        return;
    }
    m_bufferLogTable->setRowCount(bufferRecords.size());
    for (qsizetype row = 0; row < bufferRecords.size(); ++row) {
        const BufferLog buffer = bufferLogFromRecord(bufferRecords.at(row));
        m_bufferLogTable->setItem(row, 0, new QTableWidgetItem(buffer.timestamp.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))));
        m_bufferLogTable->setItem(row, 1, new QTableWidgetItem(QString::number(buffer.projectId)));
        m_bufferLogTable->setItem(row, 2, new QTableWidgetItem(QString::number(buffer.durationHours, 'f', 2)));
        m_bufferLogTable->setItem(row, 3, new QTableWidgetItem(buffer.latestEnd.toString(QStringLiteral("dd.MM.yyyy"))));
        m_bufferLogTable->setItem(row, 4, new QTableWidgetItem(buffer.calculatedEnd.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
        m_bufferLogTable->setItem(row, 5, new QTableWidgetItem(QString::number(buffer.bufferHours, 'f', 2)));
    }

    const QList<QVariantMap> eventRecords = m_storage->list(Table::Ereignisprotokoll, &ok);
    if (!ok) {
        showError(QStringLiteral("Protokollfehler"), m_storage->lastError());
        return;
    }
    m_eventLogTable->setRowCount(eventRecords.size());
    for (qsizetype row = 0; row < eventRecords.size(); ++row) {
        const EventLog event = eventLogFromRecord(eventRecords.at(row));
        m_eventLogTable->setItem(row, 0, new QTableWidgetItem(event.timestamp.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))));
        m_eventLogTable->setItem(row, 1, new QTableWidgetItem(event.source));
        m_eventLogTable->setItem(row, 2, new QTableWidgetItem(event.event));
        m_eventLogTable->setItem(row, 3, new QTableWidgetItem(event.detail));
    }
}

void MainWindow::refreshActivityCombo()
{
    bool ok = false;
    const QList<Activity> activities = activityData(&ok);
    if (!ok) {
        showError(QStringLiteral("Tätigkeitsfehler"), m_storage->lastError());
        return;
    }
    const QList<Project> projects = projectData(&ok);
    if (!ok) {
        showError(QStringLiteral("Tätigkeitsfehler"), m_storage->lastError());
        return;
    }
    QHash<Id, QString> projectNames;
    for (const Project &project : projects) {
        projectNames.insert(project.id, project.name);
    }
    const Id selected = m_timerActivity->currentData().toInt();
    m_timerActivity->clear();
    for (const Activity &activity : activities) {
        m_timerActivity->addItem(QStringLiteral("%1: %2").arg(projectNames.value(activity.projectId), activity.name),
                                 activity.id);
    }
    const int index = m_timerActivity->findData(selected);
    if (index >= 0) {
        m_timerActivity->setCurrentIndex(index);
    }
}

void MainWindow::refreshTimerState()
{
    if (!m_storage) {
        return;
    }
    TimeStore store(*m_storage);
    bool ok = false;
    m_activeTimer = store.activeTimer(&ok);
    if (!ok) {
        showError(QStringLiteral("Timerfehler"), store.lastError());
        return;
    }
    const QList<TimeEntry> entries = store.entries(&ok);
    if (!ok) {
        showError(QStringLiteral("Timerfehler"), store.lastError());
        return;
    }
    QList<TimeEntry> todayEntries;
    const QDate today = QDate::currentDate();
    for (const TimeEntry &entry : entries) {
        if (entry.begin.date() == today) {
            todayEntries.append(entry);
        }
    }
    m_todayHours = recordedHours(todayEntries, 0, QDateTime::currentDateTime());
    m_timerButton->setText(m_activeTimer.has_value() ? QStringLiteral("Timer stoppen")
                                                     : QStringLiteral("Timer starten"));
    m_timerActivity->setEnabled(!m_activeTimer.has_value());
    updateTimerDisplay();
}

void MainWindow::updateTimerDisplay()
{
    if (!m_activeTimer.has_value()) {
        m_timerElapsed->setText(QStringLiteral("Kein Timer aktiv"));
    } else {
        const qint64 seconds = std::max<qint64>(0, m_activeTimer->begin.secsTo(QDateTime::currentDateTime()));
        const qint64 hours = seconds / 3600;
        const qint64 minutes = (seconds % 3600) / 60;
        const qint64 remainder = seconds % 60;
        m_timerElapsed->setText(QStringLiteral("Laufzeit: %1:%2:%3")
                                    .arg(hours)
                                    .arg(minutes, 2, 10, QLatin1Char('0'))
                                    .arg(remainder, 2, 10, QLatin1Char('0')));
    }
    m_todaySum->setText(QStringLiteral("Heute: %1 h").arg(QString::number(m_todayHours, 'f', 2)));
}

void MainWindow::createProject()
{
    if (!storageReady()) {
        return;
    }
    Project project;
    project.durationHours = 8.0;
    project.latestEnd = QDate::currentDate().addDays(7);
    project.status = ProjectStatus::Geplant;
    project.createdAt = QDateTime::currentDateTime();
    ProjectDialog dialog(this);
    dialog.setProject(project, {});
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    ProjectStore store(*m_storage);
    bool ok = false;
    const Id projectId = store.createProject(dialog.project(), &ok);
    if (!ok) {
        showError(QStringLiteral("Projektfehler"), store.lastError());
        return;
    }
    for (Activity activity : dialog.activities()) {
        activity.projectId = projectId;
        if (m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok) <= 0 || !ok) {
            showError(QStringLiteral("Tätigkeitsfehler"), m_storage->lastError());
            return;
        }
    }
    recordEvent(QStringLiteral("Projekt angelegt"), QStringLiteral("Projekt %1").arg(projectId));
    refreshAll();
}

void MainWindow::editProject()
{
    if (!storageReady() || selectedProjectId() <= 0) {
        return;
    }
    ProjectStore store(*m_storage);
    bool ok = false;
    const auto project = store.project(selectedProjectId(), &ok);
    if (!ok || !project.has_value()) {
        showError(QStringLiteral("Projektfehler"), store.lastError());
        return;
    }
    QList<Activity> activities;
    for (const Activity &activity : activityData(&ok)) {
        if (activity.projectId == project->id) {
            activities.append(activity);
        }
    }
    ProjectDialog dialog(this);
    dialog.setProject(*project, activities);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    if (!store.updateProject(dialog.project(), &ok) || !ok) {
        showError(QStringLiteral("Projektfehler"), store.lastError());
        return;
    }
    for (Activity activity : dialog.activities()) {
        activity.projectId = project->id;
        if (activity.id > 0) {
            if (!m_storage->update(Table::Taetigkeit, activity.id, toRecord(activity), &ok) || !ok) {
                showError(QStringLiteral("Tätigkeitsfehler"), m_storage->lastError());
                return;
            }
        } else if (m_storage->insert(Table::Taetigkeit, toRecord(activity), &ok) <= 0 || !ok) {
            showError(QStringLiteral("Tätigkeitsfehler"), m_storage->lastError());
            return;
        }
    }
    recordEvent(QStringLiteral("Projekt geändert"), QStringLiteral("Projekt %1").arg(project->id));
    refreshAll();
}

void MainWindow::changeProjectStatus()
{
    if (!storageReady() || selectedProjectId() <= 0) {
        return;
    }
    ProjectStore store(*m_storage);
    bool ok = false;
    const auto project = store.project(selectedProjectId(), &ok);
    if (!ok || !project.has_value()) {
        showError(QStringLiteral("Projektfehler"), store.lastError());
        return;
    }
    const QList<ProjectStatus> allStatuses = {ProjectStatus::Geplant, ProjectStatus::Aktiv,
                                              ProjectStatus::Abgeschlossen, ProjectStatus::VorzeitigBeendet,
                                              ProjectStatus::Abgebrochen};
    QList<ProjectStatus> targets;
    QStringList labels;
    for (ProjectStatus status : allStatuses) {
        if (canTransition(project->status, status)) {
            targets.append(status);
            labels.append(toString(status));
        }
    }
    if (targets.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Status"), QStringLiteral("Für den Endstatus sind keine weiteren Übergänge vorgesehen."));
        return;
    }
    bool accepted = false;
    const QString selected = QInputDialog::getItem(this, QStringLiteral("Status ändern"), QStringLiteral("Neuer Status"),
                                                   labels, 0, false, &accepted);
    if (!accepted) {
        return;
    }
    const int index = labels.indexOf(selected);
    Project updated;
    if (!store.changeStatus(project->id, targets.at(index), QDateTime::currentDateTime(), updated)) {
        showError(QStringLiteral("Statusfehler"), store.lastError());
        return;
    }
    refreshAll();
}

void MainWindow::planSelectedProject()
{
    if (!storageReady() || selectedProjectId() <= 0) {
        return;
    }
    bool modeAccepted = false;
    const QStringList modes = {QStringLiteral("Rückwärts ab Endtermin"), QStringLiteral("Vorwärts ab jetzt")};
    const QString mode = QInputDialog::getItem(this, QStringLiteral("Projekt terminieren"),
                                               QStringLiteral("Berechnungsrichtung"), modes, 0, false, &modeAccepted);
    if (!modeAccepted) {
        return;
    }
    const bool backward = mode == modes.first();

    ProjectStore projectStore(*m_storage);
    bool ok = false;
    const auto selectedProject = projectStore.project(selectedProjectId(), &ok);
    if (!ok || !selectedProject.has_value()) {
        showError(QStringLiteral("Planungsfehler"), projectStore.lastError());
        return;
    }
    Project project = *selectedProject;

    for (int attempt = 0; attempt < 3; ++attempt) {
        const QList<Activity> activities = activityData(&ok);
        if (!ok) {
            showError(QStringLiteral("Planungsfehler"), m_storage->lastError());
            return;
        }
        const QList<TimeEntry> entries = TimeStore(*m_storage).entries(&ok);
        if (!ok) {
            showError(QStringLiteral("Planungsfehler"), m_storage->lastError());
            return;
        }
        CalendarInput input = CalendarStore(*m_storage).calendarInput(&ok);
        if (!ok) {
            showError(QStringLiteral("Planungsfehler"), m_storage->lastError());
            return;
        }
        input.workingTimes = m_config->workingTimes();
        const QDateTime now = QDateTime::currentDateTime();
        QList<Block> preview;
        bool restart = false;
        bool cancelled = false;

        for (const Activity &activity : activities) {
            if (activity.projectId != project.id) {
                continue;
            }
            const double remaining = activity.plannedHours - recordedHours(entries, activity.id, now);
            if (remaining <= 0.0) {
                continue;
            }
            PlanningRequest request;
            request.projectId = project.id;
            request.activityId = activity.id;
            request.durationHours = remaining;
            request.latestEnd = project.latestEnd;
            request.minimumBlockMinutes = m_config->minimumBlockMinutes();
            request.bufferWarningThresholdHours = m_config->bufferWarningThreshold();
            if (!backward) {
                request.start = now;
            }
            const PlanningResult result = backward ? planBackward(request, input) : planForward(request, input);

            if (result.calculatedEnd.has_value()) {
                BufferLog buffer;
                buffer.projectId = project.id;
                buffer.timestamp = now;
                buffer.durationHours = remaining;
                buffer.latestEnd = project.latestEnd;
                buffer.calculatedEnd = *result.calculatedEnd;
                buffer.bufferHours = result.bufferHours;
                if (m_storage->insert(Table::Pufferprotokoll, toRecord(buffer), &ok) <= 0 || !ok) {
                    showError(QStringLiteral("Protokollfehler"), m_storage->lastError());
                    return;
                }
            }

            if (!result.deadlineFeasible) {
                recordEvent(QStringLiteral("Endterminwarnung"),
                            QStringLiteral("Projekt %1, Tätigkeit %2: %3").arg(project.id).arg(activity.id).arg(result.message));
                QDate suggestion = suggestNewDeadline(request, input, QDate::currentDate());
                if (!suggestion.isValid()) {
                    suggestion = project.latestEnd.addDays(7);
                }
                DeadlineWarningDialog dialog(suggestion, this);
                if (dialog.exec() != QDialog::Accepted) {
                    cancelled = true;
                    break;
                }
                project.latestEnd = dialog.selectedDate();
                if (!projectStore.updateProject(project, &ok) || !ok) {
                    showError(QStringLiteral("Planungsfehler"), projectStore.lastError());
                    return;
                }
                recordEvent(QStringLiteral("Endtermin geändert"),
                            QStringLiteral("Projekt %1: %2").arg(project.id).arg(project.latestEnd.toString(QStringLiteral("yyyy-MM-dd"))));
                restart = true;
                break;
            }

            if (result.bufferWarningNeeded) {
                BufferWarningDialog dialog(result.bufferHours, this);
                if (dialog.exec() != QDialog::Accepted) {
                    cancelled = true;
                    break;
                }
                if (dialog.choice() == BufferWarningDialog::Choice::Recalculate) {
                    const QDate suggestion = suggestNewDeadline(request, input, QDate::currentDate());
                    if (!suggestion.isValid()) {
                        showError(QStringLiteral("Planungsfehler"),
                                  QStringLiteral("Für die Neuberechnung konnte kein gültiger Endterminvorschlag ermittelt werden."));
                        return;
                    }
                    project.latestEnd = suggestion;
                    if (!projectStore.updateProject(project, &ok) || !ok) {
                        showError(QStringLiteral("Planungsfehler"), projectStore.lastError());
                        return;
                    }
                    recordEvent(QStringLiteral("Neuberechnung mit Vorschlag"),
                                QStringLiteral("Projekt %1: %2").arg(project.id).arg(suggestion.toString(QStringLiteral("yyyy-MM-dd"))));
                    restart = true;
                    break;
                }
                recordEvent(QStringLiteral("Pufferwarnung bestätigt"),
                            QStringLiteral("Projekt %1, Tätigkeit %2").arg(project.id).arg(activity.id));
            }

            for (Block block : result.blocks) {
                block.fixed = true;
                block.projectName = project.name;
                block.activityName = activity.name;
                block.remainingHours = remaining;
                block.bufferHours = result.bufferHours;
                preview.append(block);
                input.fixedBlocks.append(block);
            }
        }

        if (cancelled) {
            return;
        }
        if (restart) {
            continue;
        }
        if (preview.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Projekt terminieren"),
                                     QStringLiteral("Für das Projekt sind keine offenen Reststunden zu verplanen."));
            return;
        }

        PreviewDialog dialog(preview, this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        CalendarStore store(*m_storage);
        for (const Block &block : preview) {
            Id id = 0;
            if (!store.insertBlock(block, id)) {
                showError(QStringLiteral("Fixierungsfehler"), store.lastError());
                return;
            }
        }
        recordEvent(QStringLiteral("Planung fixiert"),
                    QStringLiteral("Projekt %1: %2 Blöcke").arg(project.id).arg(preview.size()));
        refreshAll();
        return;
    }
    showError(QStringLiteral("Planungsfehler"),
              QStringLiteral("Der Endtermin konnte auch nach drei Vorschlagsrunden nicht haltbar geplant werden. Prüfen Sie Dauer, Arbeitszeiten und Abwesenheiten."));
}

void MainWindow::createBlock()
{
    if (!storageReady()) {
        return;
    }
    bool ok = false;
    BlockDialog dialog(this);
    dialog.setActivities(activityData(&ok), projectData(&ok));
    Block block;
    block.begin = QDateTime::currentDateTime();
    block.end = block.begin.addSecs(3600);
    block.type = BlockType::Geplant;
    block.fixed = true;
    dialog.setBlock(block);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    Id id = 0;
    CalendarStore store(*m_storage);
    if (!store.insertBlock(dialog.block(), id)) {
        showError(QStringLiteral("Terminfehler"), store.lastError());
        return;
    }
    recordEvent(QStringLiteral("Block eingetragen"), QStringLiteral("Block %1").arg(id));
    refreshAll();
}

void MainWindow::createSeries()
{
    if (!storageReady()) {
        return;
    }
    bool ok = false;
    BlockDialog blockDialog(this);
    blockDialog.setActivities(activityData(&ok), projectData(&ok));
    Block block;
    block.begin = QDateTime::currentDateTime();
    block.end = block.begin.addSecs(3600);
    block.fixed = true;
    blockDialog.setBlock(block);
    if (blockDialog.exec() != QDialog::Accepted) {
        return;
    }
    SeriesDialog seriesDialog(this);
    if (seriesDialog.exec() != QDialog::Accepted) {
        return;
    }
    QList<Id> ids;
    CalendarStore store(*m_storage);
    if (!store.insertSeries(blockDialog.block(), seriesDialog.rule(), ids)) {
        showError(QStringLiteral("Serienfehler"), store.lastError());
        return;
    }
    recordEvent(QStringLiteral("Serie eingetragen"), QStringLiteral("%1 Termine").arg(ids.size()));
    refreshAll();
}

void MainWindow::captureCalendarBlock()
{
    if (!storageReady()) {
        return;
    }
    bool ok = false;
    BlockDialog dialog(this);
    dialog.setActivities(activityData(&ok), projectData(&ok));
    Block block;
    block.begin = QDateTime::currentDateTime().addSecs(-3600);
    block.end = QDateTime::currentDateTime();
    block.type = BlockType::Erfasst;
    block.fixed = true;
    dialog.setBlock(block);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    Id id = 0;
    TimeStore store(*m_storage);
    if (!store.addCalendarBlock(dialog.block(), id)) {
        showError(QStringLiteral("Zeiterfassungsfehler"), store.lastError());
        return;
    }
    recordEvent(QStringLiteral("Kalenderblock erfasst"), QStringLiteral("Zeiterfassung %1").arg(id));
    refreshAll();
}

void MainWindow::enterManualTime()
{
    if (!storageReady()) {
        return;
    }
    bool ok = false;
    ManualTimeDialog dialog(this);
    dialog.setActivities(activityData(&ok), projectData(&ok));
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const TimeEntry entry = dialog.timeEntry();
    Id id = 0;
    TimeStore store(*m_storage);
    if (!store.addManualEntry(entry.activityId, entry.begin, entry.end.value(), id)) {
        showError(QStringLiteral("Zeiterfassungsfehler"), store.lastError());
        return;
    }
    processMonitorEvent(MonitorEvent::ManualTimeEntry);
    refreshAll();
}

void MainWindow::createAbsence()
{
    if (!storageReady()) {
        return;
    }
    AbsenceDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    bool ok = false;
    const Id id = m_storage->insert(Table::Abwesenheit, toRecord(dialog.absence()), &ok);
    if (!ok) {
        showError(QStringLiteral("Abwesenheitsfehler"), m_storage->lastError());
        return;
    }
    recordEvent(QStringLiteral("Abwesenheit eingetragen"), QStringLiteral("Abwesenheit %1").arg(id));
    refreshAll();
}

void MainWindow::exportIcs()
{
    if (!storageReady()) {
        return;
    }
    bool ok = false;
    const QList<Project> projects = projectData(&ok);
    if (!ok) {
        showError(QStringLiteral("Exportfehler"), m_storage->lastError());
        return;
    }
    ExportDialog dialog(this);
    dialog.setProjects(projects, selectedProjectId());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("ICS-Datei speichern"), QStringLiteral("lebender-kalender.ics"),
                                                      QStringLiteral("ICS-Dateien (*.ics)"));
    if (path.isEmpty()) {
        return;
    }
    const QList<Block> blocks = CalendarStore(*m_storage).blocks(&ok);
    if (!ok) {
        showError(QStringLiteral("Exportfehler"), m_storage->lastError());
        return;
    }
    std::optional<QDate> from;
    std::optional<QDate> to;
    if (dialog.scope() == ExportDialog::Scope::Period) {
        from = dialog.from();
        to = dialog.to();
    }
    const QList<Block> selected = ics::selectBlocks(blocks, dialog.projectId(), from, to);
    QString error;
    if (!ics::writeCalendar(path, selected, QDateTime::currentDateTime(), &error)) {
        showError(QStringLiteral("Exportfehler"), error);
        return;
    }
    recordEvent(QStringLiteral("ICS-Export"), QStringLiteral("%1 Blöcke nach %2").arg(selected.size()).arg(path));
    QMessageBox::information(this, QStringLiteral("ICS-Export"),
                             QStringLiteral("%1 fixierte Blöcke wurden exportiert. Die Datei kann jetzt in Google Kalender importiert werden.")
                                 .arg(selected.size()));
    refreshLogs();
}

void MainWindow::exportLog()
{
    if (!storageReady()) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Protokoll speichern"),
                                                      QStringLiteral("lebender-kalender-protokoll.txt"),
                                                      QStringLiteral("Textdateien (*.txt)"));
    if (path.isEmpty()) {
        return;
    }
    recordEvent(QStringLiteral("Protokollexport"), path);
    LogStore store(*m_storage);
    QString error;
    if (!store.exportText(path, &error)) {
        showError(QStringLiteral("Protokollexport"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("Protokollexport"),
                             QStringLiteral("Puffer- und Ereignisprotokoll wurden als UTF-8-Textdatei gespeichert."));
    refreshLogs();
}

void MainWindow::toggleTimer()
{
    if (!storageReady()) {
        return;
    }
    TimeStore store(*m_storage);
    const QDateTime now = QDateTime::currentDateTime();
    if (m_activeTimer.has_value()) {
        TimeEntry stopped;
        if (!store.stopActiveTimer(now, stopped)) {
            showError(QStringLiteral("Timerfehler"), store.lastError());
            return;
        }
        processMonitorEvent(MonitorEvent::TimerStopped);
    } else {
        const Id activityId = m_timerActivity->currentData().toInt();
        if (activityId <= 0) {
            showError(QStringLiteral("Timerfehler"),
                      QStringLiteral("Wählen Sie zuerst eine Tätigkeit aus. Legen Sie bei Bedarf ein Projekt mit Tätigkeit an."));
            return;
        }
        TimeEntry created;
        if (!store.startTimer(activityId, now, created)) {
            showError(QStringLiteral("Timerfehler"), store.lastError());
            return;
        }
    }
    refreshAll();
}

void MainWindow::processMonitorEvent(MonitorEvent event)
{
    if (!storageReady()) {
        return;
    }
    MonitorService service(*m_storage, *m_config);
    RecalculationResult result;
    if (!service.processEvent(event, QDateTime::currentDateTime(), std::nullopt, std::nullopt, &result)) {
        showError(QStringLiteral("Überwachungsfehler"), service.lastError());
        return;
    }
    if (!result.warnings.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Planungswarnung"), result.warnings.join(QStringLiteral("\n")));
    }
    refreshAll();
}
