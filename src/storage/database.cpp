#include "storage/database.h"

#include "schema_sql.h"

#include <QByteArray>
#include <QRegularExpression>

#include <cstring>

namespace lk::storage {

Database::Database(DatabaseConfig config)
    : m_config(std::move(config))
{
}

Database::~Database()
{
    close();
}

bool Database::open()
{
    close();
    m_lastError.clear();

    static const QRegularExpression schemaPattern(QStringLiteral("^[A-Za-z0-9_]+$"));
    if (!schemaPattern.match(m_config.schema).hasMatch()) {
        m_lastError = QStringLiteral("Der Datenbankname ist ungültig. Verwenden Sie nur Buchstaben, Ziffern und Unterstriche.");
        return false;
    }
    if (m_config.port < 1 || m_config.port > 65535) {
        m_lastError = QStringLiteral("Der Datenbankport ist ungültig. Er muss zwischen 1 und 65535 liegen.");
        return false;
    }

    m_handle = mysql_init(nullptr);
    if (m_handle == nullptr) {
        m_lastError = QStringLiteral("Die Datenbankbibliothek konnte nicht initialisiert werden.");
        return false;
    }

    unsigned int timeout = 5;
    mysql_options(m_handle, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    mysql_options(m_handle, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    const QByteArray host = m_config.host.toUtf8();
    const QByteArray user = m_config.user.toUtf8();
    const QByteArray password = m_config.password.toUtf8();
    if (mysql_real_connect(m_handle, host.constData(), user.constData(), password.constData(), nullptr,
                           static_cast<unsigned int>(m_config.port), nullptr, CLIENT_MULTI_STATEMENTS) == nullptr) {
        fail(QStringLiteral("Datenbankverbindung fehlgeschlagen. Prüfen Sie Host, Port, Benutzer und Berechtigungen"));
        close();
        return false;
    }

    if (!createSchema()) {
        close();
        return false;
    }
    return true;
}

void Database::close()
{
    if (m_handle != nullptr) {
        mysql_close(m_handle);
        m_handle = nullptr;
    }
}

bool Database::isOpen() const
{
    return m_handle != nullptr;
}

bool Database::initializeSchema()
{
    if (!isOpen() && !open()) {
        return false;
    }
    if (mysql_query(m_handle, schemaSql) != 0) {
        return fail(QStringLiteral("Das Datenbankschema konnte nicht angelegt werden. Prüfen Sie die Schemaberechtigungen"));
    }
    return consumeResults();
}

QString Database::lastError() const
{
    return m_lastError;
}

bool Database::createSchema()
{
    const QByteArray schema = m_config.schema.toUtf8();
    const QByteArray statement = QByteArray("CREATE DATABASE IF NOT EXISTS `") + schema
        + "` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci";
    if (mysql_query(m_handle, statement.constData()) != 0) {
        return fail(QStringLiteral("Die Datenbank konnte nicht angelegt werden. Prüfen Sie die Schemaberechtigungen"));
    }
    if (!consumeResults()) {
        return false;
    }
    if (mysql_select_db(m_handle, schema.constData()) != 0) {
        return fail(QStringLiteral("Die Datenbank konnte nicht ausgewählt werden. Prüfen Sie den Schemanamen und die Berechtigungen"));
    }
    return true;
}

bool Database::consumeResults()
{
    int status = 0;
    do {
        MYSQL_RES *result = mysql_store_result(m_handle);
        if (result != nullptr) {
            mysql_free_result(result);
        } else if (mysql_field_count(m_handle) != 0) {
            return fail(QStringLiteral("Ein Datenbankergebnis konnte nicht gelesen werden"));
        }
        status = mysql_next_result(m_handle);
    } while (status == 0);

    if (status > 0) {
        return fail(QStringLiteral("Eine Schema-Anweisung wurde von MariaDB abgelehnt"));
    }
    return true;
}

bool Database::fail(const QString &context)
{
    const QString detail = m_handle == nullptr ? QString() : QString::fromUtf8(mysql_error(m_handle));
    m_lastError = context + QStringLiteral(": ") + detail;
    return false;
}

}
