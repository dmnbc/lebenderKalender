#pragma once

#include "storage/config.h"

#include <QString>
#include <mysql.h>

namespace lk::storage {

class Storage;

class Database
{
public:
    explicit Database(DatabaseConfig config);
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool open();
    void close();
    bool isOpen() const;
    bool initializeSchema();
    QString lastError() const;

private:
    friend class Storage;

    bool createSchema();
    bool consumeResults();
    bool fail(const QString &context);

    DatabaseConfig m_config;
    MYSQL *m_handle = nullptr;
    QString m_lastError;
};

}
