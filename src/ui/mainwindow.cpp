#include "mainwindow.h"

#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Lebender Kalender"));
    resize(1200, 800);
    setCentralWidget(new QLabel(QStringLiteral("Lebender Kalender"), this));
}
