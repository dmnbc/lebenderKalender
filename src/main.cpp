#include "monitor/delay.h"
#include "storage/config.h"
#include "storage/storage.h"
#include "ui/mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QTimer>

#include <memory>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("LebenderKalender"));
    QCoreApplication::setApplicationName(QStringLiteral("LebenderKalender"));
    QCoreApplication::setApplicationVersion(PROJECT_VERSION);

    auto config = std::make_shared<lk::storage::AppConfig>();
    auto storage = std::make_shared<lk::storage::Storage>(config->database());
    if (!storage->initialize()) {
        QMessageBox::critical(nullptr, QStringLiteral("Datenbankstart fehlgeschlagen"), storage->lastError()
                              + QStringLiteral("\n\nPrüfen Sie die Datenbankangaben in der INI-Datei und die Berechtigungen des lokalen MariaDB-Benutzers."));
        return 1;
    }

    MainWindow window;
    window.initialize(storage, config);
    window.show();
    QTimer::singleShot(0, &window, [&window]() {
        window.processMonitorEvent(lk::monitor::MonitorEvent::ProgramStart);
    });
    return QApplication::exec();
}
