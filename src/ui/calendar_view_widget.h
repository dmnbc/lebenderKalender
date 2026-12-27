#pragma once

#include "planning/schedule.h"

#include <QWidget>

class QComboBox;
class QDateEdit;
class QTableWidget;

namespace lk::ui {

class CalendarViewWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CalendarViewWidget(QWidget *parent = nullptr);

    planning::CalendarView view() const;
    QDate date() const;
    void setView(planning::CalendarView view);
    void setDate(const QDate &date);
    void setItems(const QList<planning::CalendarItem> &items);

signals:
    void changed();

private:
    QComboBox *m_view;
    QDateEdit *m_date;
    QTableWidget *m_table;
};

}
