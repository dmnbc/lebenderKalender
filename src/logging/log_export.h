#pragma once

#include "core/types.h"

#include <QByteArray>

namespace lk::logging {

QByteArray logText(const QList<BufferLog> &bufferLogs, const QList<EventLog> &eventLogs);
bool writeLogText(const QString &filePath, const QList<BufferLog> &bufferLogs, const QList<EventLog> &eventLogs,
                  QString *errorMessage = nullptr);

}
