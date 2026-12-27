#pragma once

#include "core/types.h"

#include <QByteArray>
#include <optional>

namespace lk::ics {

QList<Block> selectBlocks(const QList<Block> &blocks, const std::optional<Id> &projectId,
                          const std::optional<QDate> &from, const std::optional<QDate> &to);
QByteArray exportCalendar(const QList<Block> &blocks, const QDateTime &timestamp);
QByteArray foldLine(const QString &line);
QString escapeText(const QString &value);
bool writeCalendar(const QString &filePath, const QList<Block> &blocks, const QDateTime &timestamp,
                   QString *errorMessage = nullptr);

}
