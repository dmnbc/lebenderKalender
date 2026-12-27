#include "ui/mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("LebenderKalender"));
    QCoreApplication::setApplicationName(QStringLiteral("LebenderKalender"));
    QCoreApplication::setApplicationVersion(PROJECT_VERSION);

    MainWindow window;
    window.show();
    return QApplication::exec();
}
