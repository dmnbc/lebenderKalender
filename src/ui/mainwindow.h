#pragma once

#include "core/types.h"
#include "monitor/delay.h"

#include <QMainWindow>
#include <memory>
#include <optional>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTimer;

namespace lk::storage {
class AppConfig;
class Storage;
}

namespace lk::ui {
class CalendarViewWidget;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void initialize(std::shared_ptr<lk::storage::Storage> storage,
                    std::shared_ptr<lk::storage::AppConfig> config);
    void processMonitorEvent(lk::monitor::MonitorEvent event);

private:
    bool storageReady();
    void showError(const QString &action, const QString &detail);
    void recordEvent(const QString &event, const QString &detail);
    lk::Id selectedProjectId() const;
    QList<lk::Project> projectData(bool *ok = nullptr);
    QList<lk::Activity> activityData(bool *ok = nullptr);

    void refreshAll();
    void refreshCalendar();
    void refreshProjects();
    void refreshComparison();
    void refreshLogs();
    void refreshActivityCombo();
    void refreshTimerState();
    void updateTimerDisplay();

    void createProject();
    void editProject();
    void changeProjectStatus();
    void planSelectedProject();
    void createBlock();
    void createSeries();
    void captureCalendarBlock();
    void enterManualTime();
    void createAbsence();
    void exportIcs();
    void exportLog();
    void toggleTimer();

    std::shared_ptr<lk::storage::Storage> m_storage;
    std::shared_ptr<lk::storage::AppConfig> m_config;
    QListWidget *m_projectList;
    lk::ui::CalendarViewWidget *m_calendar;
    QTableWidget *m_comparisonTable;
    QTableWidget *m_bufferLogTable;
    QTableWidget *m_eventLogTable;
    QComboBox *m_timerActivity;
    QPushButton *m_timerButton;
    QLabel *m_timerElapsed;
    QLabel *m_todaySum;
    QTimer *m_clockTimer;
    QTimer *m_monitorTimer;
    std::optional<lk::TimeEntry> m_activeTimer;
    double m_todayHours = 0.0;
};
