#include "logging/log_export.h"

#include <QFile>

namespace lk::logging {
namespace {

QString timestamp(const QDateTime &value)
{
    return value.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

}

QByteArray logText(const QList<BufferLog> &bufferLogs, const QList<EventLog> &eventLogs)
{
    QStringList lines;
    lines.append(QStringLiteral("Pufferprotokoll"));
    for (const BufferLog &buffer : bufferLogs) {
        lines.append(QStringLiteral("%1 | Projekt %2 | Dauer %3 h | Endtermin %4 | Berechnetes Ende %5 | Puffer %6 h")
                         .arg(timestamp(buffer.timestamp))
                         .arg(buffer.projectId)
                         .arg(QString::number(buffer.durationHours, 'f', 2))
                         .arg(buffer.latestEnd.toString(QStringLiteral("yyyy-MM-dd")),
                              timestamp(buffer.calculatedEnd))
                         .arg(QString::number(buffer.bufferHours, 'f', 2)));
    }
    lines.append(QStringLiteral("Ereignisprotokoll"));
    for (EventLog event : eventLogs) {
        event.detail.replace(QStringLiteral("\r\n"), QStringLiteral(" "));
        event.detail.replace(QStringLiteral("\n"), QStringLiteral(" "));
        event.detail.replace(QStringLiteral("\r"), QStringLiteral(" "));
        lines.append(QStringLiteral("%1 | %2 | %3 | %4")
                         .arg(timestamp(event.timestamp), event.source, event.event, event.detail));
    }
    return (lines.join(QStringLiteral("\r\n")) + QStringLiteral("\r\n")).toUtf8();
}

bool writeLogText(const QString &filePath, const QList<BufferLog> &bufferLogs, const QList<EventLog> &eventLogs,
                  QString *errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Die Protokolldatei konnte nicht zum Schreiben geöffnet werden: ") + file.errorString();
        }
        return false;
    }
    const QByteArray content = logText(bufferLogs, eventLogs);
    if (file.write(content) != content.size() || !file.flush()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Die Protokolldatei konnte nicht vollständig geschrieben werden: ") + file.errorString();
        }
        return false;
    }
    file.close();
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

}
