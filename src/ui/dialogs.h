#pragma once

#include "core/types.h"
#include "planning/schedule.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDateTimeEdit;
class QDialogButtonBox;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace lk::ui {

class BufferWarningDialog : public QDialog
{
    Q_OBJECT
public:
    enum class Choice { FixAnyway, Recalculate, Cancel };
    explicit BufferWarningDialog(double bufferHours, QWidget *parent = nullptr);
    Choice choice() const;

private:
    Choice m_choice = Choice::Cancel;
};

class DeadlineWarningDialog : public QDialog
{
    Q_OBJECT
public:
    enum class Choice { UseSuggestion, ChooseOwn, Cancel };
    DeadlineWarningDialog(const QDate &suggestion, QWidget *parent = nullptr);
    Choice choice() const;
    QDate selectedDate() const;

private:
    Choice m_choice = Choice::Cancel;
    QDate m_suggestion;
    QDateEdit *m_ownDate;
};

class PreviewDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PreviewDialog(const QList<Block> &blocks, QWidget *parent = nullptr);
    void setBlocks(const QList<Block> &blocks);

private:
    QTableWidget *m_table;
};

class ProjectDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ProjectDialog(QWidget *parent = nullptr);
    void setProject(const Project &project, const QList<Activity> &activities);
    Project project() const;
    QList<Activity> activities() const;
    void accept() override;

private:
    Project m_project;
    QLineEdit *m_name;
    QDoubleSpinBox *m_duration;
    QDateEdit *m_latestEnd;
    QListWidget *m_activityList;
    QLineEdit *m_activityName;
    QDoubleSpinBox *m_activityHours;
};

class AbsenceDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AbsenceDialog(QWidget *parent = nullptr);
    void setAbsence(const Absence &absence);
    Absence absence() const;
    void accept() override;

private:
    Id m_absenceId = 0;
    QComboBox *m_type;
    QDateTimeEdit *m_from;
    QDateTimeEdit *m_to;
};

class SeriesDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SeriesDialog(QWidget *parent = nullptr);
    void setRule(const planning::SeriesRule &rule);
    planning::SeriesRule rule() const;

private:
    QComboBox *m_unit;
    QSpinBox *m_interval;
    QSpinBox *m_count;
    QCheckBox *m_useUntil;
    QDateEdit *m_until;
};

class BlockDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BlockDialog(QWidget *parent = nullptr);
    void setActivities(const QList<Activity> &activities, const QList<Project> &projects);
    void setBlock(const Block &block);
    Block block() const;
    void accept() override;

private:
    Block m_block;
    QComboBox *m_activity;
    QDateTimeEdit *m_begin;
    QDateTimeEdit *m_end;
    QComboBox *m_type;
    QCheckBox *m_fixed;
};

class ManualTimeDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ManualTimeDialog(QWidget *parent = nullptr);
    void setActivities(const QList<Activity> &activities, const QList<Project> &projects);
    TimeEntry timeEntry() const;
    void accept() override;

private:
    QComboBox *m_activity;
    QDateTimeEdit *m_begin;
    QDateTimeEdit *m_end;
};

class ExportDialog : public QDialog
{
    Q_OBJECT
public:
    enum class Scope { SelectedProject, Period, All };
    explicit ExportDialog(QWidget *parent = nullptr);
    void setProjects(const QList<Project> &projects, Id selectedProjectId);
    Scope scope() const;
    std::optional<Id> projectId() const;
    QDate from() const;
    QDate to() const;
    void accept() override;

private:
    QComboBox *m_scope;
    QComboBox *m_project;
    QDateEdit *m_from;
    QDateEdit *m_to;
};

}
