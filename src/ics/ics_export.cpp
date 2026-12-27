#include "ics/ics_export.h"

#include <QFile>
#include <QTimeZone>

#include <algorithm>

namespace lk::ics {
namespace {

QString localTimestamp(const QDateTime &value)
{
    return value.toString(QStringLiteral("yyyyMMdd'T'HHmmss"));
}

QString utcTimestamp(const QDateTime &value)
{
    const QTimeZone berlin(QByteArrayLiteral("Europe/Berlin"));
    const QDateTime localized(value.date(), value.time(), berlin);
    return localized.toUTC().toString(QStringLiteral("yyyyMMdd'T'HHmmss'Z'"));
}

int utf8CharacterLength(unsigned char lead)
{
    if ((lead & 0x80U) == 0) {
        return 1;
    }
    if ((lead & 0xE0U) == 0xC0U) {
        return 2;
    }
    if ((lead & 0xF0U) == 0xE0U) {
        return 3;
    }
    if ((lead & 0xF8U) == 0xF0U) {
        return 4;
    }
    return 1;
}

}

QList<Block> selectBlocks(const QList<Block> &blocks, const std::optional<Id> &projectId,
                          const std::optional<QDate> &from, const std::optional<QDate> &to)
{
    QList<Block> selected;
    for (const Block &block : blocks) {
        if (!block.fixed || (projectId.has_value() && block.projectId != *projectId)) {
            continue;
        }
        if (from.has_value() && block.begin.date() < *from) {
            continue;
        }
        if (to.has_value() && block.begin.date() > *to) {
            continue;
        }
        selected.append(block);
    }
    return selected;
}

QByteArray exportCalendar(const QList<Block> &blocks, const QDateTime &timestamp)
{
    QList<Block> events;
    for (const Block &block : blocks) {
        if (block.fixed && block.id > 0 && block.begin.isValid() && block.end.isValid() && block.end > block.begin) {
            events.append(block);
        }
    }
    std::sort(events.begin(), events.end(), [](const Block &left, const Block &right) {
        if (left.begin == right.begin) {
            return left.id < right.id;
        }
        return left.begin < right.begin;
    });

    QByteArray output;
    const auto appendLine = [&output](const QString &line) {
        output += foldLine(line);
    };
    appendLine(QStringLiteral("BEGIN:VCALENDAR"));
    appendLine(QStringLiteral("VERSION:2.0"));
    appendLine(QStringLiteral("PRODID:-//LebenderKalender//Lebender Kalender 1.0//DE"));
    appendLine(QStringLiteral("CALSCALE:GREGORIAN"));
    appendLine(QStringLiteral("METHOD:PUBLIC"));
    appendLine(QStringLiteral("BEGIN:VTIMEZONE"));
    appendLine(QStringLiteral("TZID:Europe/Berlin"));
    appendLine(QStringLiteral("BEGIN:DAYLIGHT"));
    appendLine(QStringLiteral("TZOFFSETFROM:+0100"));
    appendLine(QStringLiteral("TZOFFSETTO:+0200"));
    appendLine(QStringLiteral("TZNAME:CEST"));
    appendLine(QStringLiteral("DTSTART:19700329T020000"));
    appendLine(QStringLiteral("RRULE:FREQ=YEARLY;BYMONTH=3;BYDAY=-1SU"));
    appendLine(QStringLiteral("END:DAYLIGHT"));
    appendLine(QStringLiteral("BEGIN:STANDARD"));
    appendLine(QStringLiteral("TZOFFSETFROM:+0200"));
    appendLine(QStringLiteral("TZOFFSETTO:+0100"));
    appendLine(QStringLiteral("TZNAME:CET"));
    appendLine(QStringLiteral("DTSTART:19701025T030000"));
    appendLine(QStringLiteral("RRULE:FREQ=YEARLY;BYMONTH=10;BYDAY=-1SU"));
    appendLine(QStringLiteral("END:STANDARD"));
    appendLine(QStringLiteral("END:VTIMEZONE"));

    for (const Block &block : events) {
        appendLine(QStringLiteral("BEGIN:VEVENT"));
        appendLine(QStringLiteral("UID:block-%1@lebender-kalender.local").arg(block.id));
        appendLine(QStringLiteral("DTSTAMP:") + utcTimestamp(timestamp));
        appendLine(QStringLiteral("DTSTART;TZID=Europe/Berlin:") + localTimestamp(block.begin));
        appendLine(QStringLiteral("DTEND;TZID=Europe/Berlin:") + localTimestamp(block.end));
        const QString summary = block.projectName.isEmpty() ? block.activityName
                                                            : QStringLiteral("%1: %2").arg(block.projectName, block.activityName);
        appendLine(QStringLiteral("SUMMARY:") + escapeText(summary));
        const QString description = QStringLiteral("Projekt: %1\nRestdauer: %2 h\nPufferstand: %3 h")
                                        .arg(block.projectName)
                                        .arg(QString::number(block.remainingHours, 'f', 2))
                                        .arg(QString::number(block.bufferHours, 'f', 2));
        appendLine(QStringLiteral("DESCRIPTION:") + escapeText(description));
        appendLine(QStringLiteral("END:VEVENT"));
    }
    appendLine(QStringLiteral("END:VCALENDAR"));
    return output;
}

QByteArray foldLine(const QString &line)
{
    const QByteArray utf8 = line.toUtf8();
    QByteArray output;
    QByteArray current;
    int limit = 75;
    qsizetype index = 0;
    while (index < utf8.size()) {
        const int characterLength = std::min<int>(utf8CharacterLength(static_cast<unsigned char>(utf8.at(index))),
                                                  static_cast<int>(utf8.size() - index));
        if (current.size() + characterLength > limit) {
            output += current;
            output += "\r\n ";
            current.clear();
            limit = 74;
        }
        current += utf8.mid(index, characterLength);
        index += characterLength;
    }
    output += current;
    output += "\r\n";
    return output;
}

QString escapeText(const QString &value)
{
    QString escaped = value;
    escaped.replace(QStringLiteral("\\"), QStringLiteral("\\\\"));
    escaped.replace(QStringLiteral(";"), QStringLiteral("\\;"));
    escaped.replace(QStringLiteral(","), QStringLiteral("\\,"));
    escaped.replace(QStringLiteral("\r\n"), QStringLiteral("\\n"));
    escaped.replace(QStringLiteral("\n"), QStringLiteral("\\n"));
    escaped.replace(QStringLiteral("\r"), QStringLiteral("\\n"));
    return escaped;
}

bool writeCalendar(const QString &filePath, const QList<Block> &blocks, const QDateTime &timestamp,
                   QString *errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Die ICS-Datei konnte nicht zum Schreiben geöffnet werden: ") + file.errorString();
        }
        return false;
    }
    const QByteArray content = exportCalendar(blocks, timestamp);
    if (file.write(content) != content.size() || !file.flush()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Die ICS-Datei konnte nicht vollständig geschrieben werden: ") + file.errorString();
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
