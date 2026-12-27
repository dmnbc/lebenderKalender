#pragma once

#include "core/types.h"

#include <QSettings>
#include <QString>

namespace lk::storage {

struct DatabaseConfig {
    QString host = QStringLiteral("localhost");
    int port = 3306;
    QString schema = QStringLiteral("lebender_kalender");
    QString user;
    QString password;
};

class AppConfig
{
public:
    explicit AppConfig(const QString &filePath = defaultConfigPath());

    static QString defaultConfigPath();
    QString filePath() const;

    DatabaseConfig database() const;
    void setDatabase(const DatabaseConfig &config);

    QList<WorkingTimeWindow> workingTimes() const;
    void setWorkingTimes(const QList<WorkingTimeWindow> &windows);

    int minimumBlockMinutes() const;
    void setMinimumBlockMinutes(int minutes);

    double bufferWarningThreshold() const;
    void setBufferWarningThreshold(double hours);

    void sync();

private:
    mutable QSettings m_settings;
    QString m_filePath;
};

}
