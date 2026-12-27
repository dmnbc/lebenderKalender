#include "storage/config.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

namespace lk::storage {

AppConfig::AppConfig(const QString &filePath)
    : m_settings(filePath, QSettings::IniFormat), m_filePath(filePath)
{
    QDir().mkpath(QFileInfo(filePath).absolutePath());
}

QString AppConfig::defaultConfigPath()
{
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (dataPath.isEmpty()) {
        dataPath = QDir::homePath();
    }
    return QDir(dataPath).filePath(QStringLiteral("LebenderKalender/lebender-kalender.ini"));
}

QString AppConfig::filePath() const
{
    return m_filePath;
}

DatabaseConfig AppConfig::database() const
{
    DatabaseConfig config;
    m_settings.beginGroup(QStringLiteral("Database"));
    config.host = m_settings.value(QStringLiteral("Host"), config.host).toString();
    config.port = m_settings.value(QStringLiteral("Port"), config.port).toInt();
    config.schema = m_settings.value(QStringLiteral("Schema"), config.schema).toString();
    config.user = m_settings.value(QStringLiteral("User")).toString();
    config.password = m_settings.value(QStringLiteral("Password")).toString();
    m_settings.endGroup();
    return config;
}

void AppConfig::setDatabase(const DatabaseConfig &config)
{
    m_settings.beginGroup(QStringLiteral("Database"));
    m_settings.setValue(QStringLiteral("Host"), config.host);
    m_settings.setValue(QStringLiteral("Port"), config.port);
    m_settings.setValue(QStringLiteral("Schema"), config.schema);
    m_settings.setValue(QStringLiteral("User"), config.user);
    if (config.password.isEmpty()) {
        m_settings.remove(QStringLiteral("Password"));
    } else {
        m_settings.setValue(QStringLiteral("Password"), config.password);
    }
    m_settings.endGroup();
}

QList<WorkingTimeWindow> AppConfig::workingTimes() const
{
    QList<WorkingTimeWindow> windows;
    m_settings.beginGroup(QStringLiteral("WorkingTime"));
    const QStringList groups = m_settings.childGroups();
    for (const QString &group : groups) {
        bool validWeekday = false;
        const int weekday = group.toInt(&validWeekday);
        if (!validWeekday || weekday < 1 || weekday > 7) {
            continue;
        }
        m_settings.beginGroup(group);
        const QTime begin = QTime::fromString(m_settings.value(QStringLiteral("Begin")).toString(), QStringLiteral("HH:mm:ss"));
        const QTime end = QTime::fromString(m_settings.value(QStringLiteral("End")).toString(), QStringLiteral("HH:mm:ss"));
        m_settings.endGroup();
        if (begin.isValid() && end.isValid() && begin < end) {
            windows.append({0, weekday, begin, end});
        }
    }
    m_settings.endGroup();

    if (windows.isEmpty()) {
        for (int weekday = 1; weekday <= 5; ++weekday) {
            windows.append({0, weekday, QTime(8, 0), QTime(17, 0)});
        }
    }

    std::sort(windows.begin(), windows.end(), [](const WorkingTimeWindow &left, const WorkingTimeWindow &right) {
        return left.weekday < right.weekday;
    });
    return windows;
}

void AppConfig::setWorkingTimes(const QList<WorkingTimeWindow> &windows)
{
    m_settings.remove(QStringLiteral("WorkingTime"));
    for (const WorkingTimeWindow &window : windows) {
        if (window.weekday < 1 || window.weekday > 7 || !window.begin.isValid() || !window.end.isValid() || window.begin >= window.end) {
            continue;
        }
        const QString base = QStringLiteral("WorkingTime/%1/").arg(window.weekday);
        m_settings.setValue(base + QStringLiteral("Begin"), window.begin.toString(QStringLiteral("HH:mm:ss")));
        m_settings.setValue(base + QStringLiteral("End"), window.end.toString(QStringLiteral("HH:mm:ss")));
    }
}

int AppConfig::minimumBlockMinutes() const
{
    return m_settings.value(QStringLiteral("Planning/MinimumBlockMinutes"), 60).toInt();
}

void AppConfig::setMinimumBlockMinutes(int minutes)
{
    m_settings.setValue(QStringLiteral("Planning/MinimumBlockMinutes"), minutes);
}

double AppConfig::bufferWarningThreshold() const
{
    return m_settings.value(QStringLiteral("Planning/BufferWarningThreshold"), 0.0).toDouble();
}

void AppConfig::setBufferWarningThreshold(double hours)
{
    m_settings.setValue(QStringLiteral("Planning/BufferWarningThreshold"), hours);
}

void AppConfig::sync()
{
    m_settings.sync();
}

}
