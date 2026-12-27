#include "ui/calendar_view_widget.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace lk::ui {

CalendarViewWidget::CalendarViewWidget(QWidget *parent)
    : QWidget(parent), m_view(new QComboBox(this)), m_date(new QDateEdit(QDate::currentDate(), this)),
      m_table(new QTableWidget(this))
{
    auto *layout = new QVBoxLayout(this);
    auto *toolbar = new QHBoxLayout;
    m_view->setObjectName(QStringLiteral("calendarViewCombo"));
    m_view->addItem(QStringLiteral("Tag"), static_cast<int>(planning::CalendarView::Day));
    m_view->addItem(QStringLiteral("Woche"), static_cast<int>(planning::CalendarView::Week));
    m_view->addItem(QStringLiteral("Monat"), static_cast<int>(planning::CalendarView::Month));
    m_view->setCurrentIndex(1);
    m_date->setObjectName(QStringLiteral("calendarDateEdit"));
    m_date->setCalendarPopup(true);
    auto *today = new QPushButton(QStringLiteral("Heute"), this);
    toolbar->addWidget(new QLabel(QStringLiteral("Ansicht"), this));
    toolbar->addWidget(m_view);
    toolbar->addWidget(new QLabel(QStringLiteral("Datum"), this));
    toolbar->addWidget(m_date);
    toolbar->addWidget(today);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    m_table->setObjectName(QStringLiteral("calendarTable"));
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({QStringLiteral("Datum"), QStringLiteral("Beginn"), QStringLiteral("Ende"),
                                        QStringLiteral("Typ"), QStringLiteral("Titel")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table);

    connect(m_view, &QComboBox::currentIndexChanged, this, [this](int) {
        emit changed();
    });
    connect(m_date, &QDateEdit::dateChanged, this, [this](const QDate &) {
        emit changed();
    });
    connect(today, &QPushButton::clicked, this, [this]() {
        m_date->setDate(QDate::currentDate());
        emit changed();
    });
}

planning::CalendarView CalendarViewWidget::view() const
{
    return static_cast<planning::CalendarView>(m_view->currentData().toInt());
}

QDate CalendarViewWidget::date() const
{
    return m_date->date();
}

void CalendarViewWidget::setView(planning::CalendarView view)
{
    m_view->setCurrentIndex(m_view->findData(static_cast<int>(view)));
}

void CalendarViewWidget::setDate(const QDate &date)
{
    m_date->setDate(date);
}

void CalendarViewWidget::setItems(const QList<planning::CalendarItem> &items)
{
    m_table->setRowCount(items.size());
    for (qsizetype row = 0; row < items.size(); ++row) {
        const planning::CalendarItem &item = items.at(row);
        QString type;
        switch (item.kind) {
        case planning::CalendarItemKind::Block:
            type = QStringLiteral("Block");
            break;
        case planning::CalendarItemKind::TimeEntry:
            type = QStringLiteral("Erfasst");
            break;
        case planning::CalendarItemKind::Absence:
            type = QStringLiteral("Abwesenheit");
            break;
        }
        m_table->setItem(row, 0, new QTableWidgetItem(item.begin.toString(QStringLiteral("dd.MM.yyyy"))));
        m_table->setItem(row, 1, new QTableWidgetItem(item.begin.toString(QStringLiteral("HH:mm"))));
        m_table->setItem(row, 2, new QTableWidgetItem(item.end.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
        m_table->setItem(row, 3, new QTableWidgetItem(type));
        m_table->setItem(row, 4, new QTableWidgetItem(item.title));
    }
}

}
