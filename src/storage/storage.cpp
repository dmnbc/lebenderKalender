#include "storage/storage.h"

#include <QByteArray>
#include <QMetaType>
#include <QStringList>

namespace lk::storage {

Storage::Storage(DatabaseConfig config)
    : m_database(std::move(config))
{
}

bool Storage::initialize()
{
    m_lastError.clear();
    if (!m_database.initializeSchema()) {
        m_lastError = m_database.lastError();
        return false;
    }
    return true;
}

bool Storage::isOpen() const
{
    return m_database.isOpen();
}

QString Storage::lastError() const
{
    return m_lastError.isEmpty() ? m_database.lastError() : m_lastError;
}

QList<QVariantMap> Storage::list(Table table, bool *ok)
{
    m_lastError.clear();
    const QString tableNameValue = tableName(table);
    if (tableNameValue.isEmpty()) {
        m_lastError = QStringLiteral("Die angeforderte Datenbanktabelle ist unbekannt.");
        return finish(false, ok), QList<QVariantMap>();
    }
    QList<QVariantMap> rows = select(QStringLiteral("SELECT * FROM `%1` ORDER BY `id`").arg(tableNameValue));
    finish(m_lastError.isEmpty(), ok);
    return rows;
}

std::optional<QVariantMap> Storage::get(Table table, Id id, bool *ok)
{
    m_lastError.clear();
    const QString tableNameValue = tableName(table);
    if (tableNameValue.isEmpty() || id <= 0) {
        m_lastError = QStringLiteral("Der angeforderte Datensatz ist ungültig.");
        finish(false, ok);
        return std::nullopt;
    }
    const QList<QVariantMap> rows = select(QStringLiteral("SELECT * FROM `%1` WHERE `id` = %2").arg(tableNameValue).arg(id));
    if (!m_lastError.isEmpty()) {
        finish(false, ok);
        return std::nullopt;
    }
    finish(true, ok);
    if (rows.isEmpty()) {
        return std::nullopt;
    }
    return rows.first();
}

int Storage::insert(Table table, const QVariantMap &values, bool *ok)
{
    m_lastError.clear();
    const QString tableNameValue = tableName(table);
    const QSet<QString> allowed = allowedColumns(table);
    if (tableNameValue.isEmpty() || values.isEmpty()) {
        m_lastError = QStringLiteral("Der Datensatz konnte nicht eingefügt werden, weil Tabelle oder Werte fehlen.");
        finish(false, ok);
        return -1;
    }

    QStringList columns;
    QStringList sqlValues;
    for (auto iterator = values.constBegin(); iterator != values.constEnd(); ++iterator) {
        if (!allowed.contains(iterator.key())) {
            m_lastError = QStringLiteral("Das Feld '%1' ist für diese Tabelle nicht zulässig.").arg(iterator.key());
            finish(false, ok);
            return -1;
        }
        auto sql = sqlValue(iterator.value());
        if (!sql.has_value()) {
            finish(false, ok);
            return -1;
        }
        columns.append(QStringLiteral("`%1`").arg(iterator.key()));
        sqlValues.append(*sql);
    }

    const QString statement = QStringLiteral("INSERT INTO `%1` (%2) VALUES (%3)")
                                  .arg(tableNameValue, columns.join(QStringLiteral(", ")), sqlValues.join(QStringLiteral(", ")));
    if (!execute(statement, QStringLiteral("Der Datensatz konnte nicht gespeichert werden"))) {
        finish(false, ok);
        return -1;
    }
    finish(true, ok);
    return static_cast<int>(mysql_insert_id(m_database.m_handle));
}

bool Storage::update(Table table, Id id, const QVariantMap &values, bool *ok)
{
    m_lastError.clear();
    const QString tableNameValue = tableName(table);
    const QSet<QString> allowed = allowedColumns(table);
    if (tableNameValue.isEmpty() || id <= 0 || values.isEmpty()) {
        m_lastError = QStringLiteral("Der Datensatz konnte nicht aktualisiert werden, weil Tabelle, ID oder Werte ungültig sind.");
        return finish(false, ok);
    }

    QStringList assignments;
    for (auto iterator = values.constBegin(); iterator != values.constEnd(); ++iterator) {
        if (!allowed.contains(iterator.key())) {
            m_lastError = QStringLiteral("Das Feld '%1' ist für diese Tabelle nicht zulässig.").arg(iterator.key());
            return finish(false, ok);
        }
        auto sql = sqlValue(iterator.value());
        if (!sql.has_value()) {
            return finish(false, ok);
        }
        assignments.append(QStringLiteral("`%1` = %2").arg(iterator.key(), *sql));
    }

    const QString statement = QStringLiteral("UPDATE `%1` SET %2 WHERE `id` = %3")
                                  .arg(tableNameValue, assignments.join(QStringLiteral(", "))).arg(id);
    return finish(execute(statement, QStringLiteral("Der Datensatz konnte nicht aktualisiert werden")), ok);
}

bool Storage::remove(Table table, Id id, bool *ok)
{
    m_lastError.clear();
    const QString tableNameValue = tableName(table);
    if (tableNameValue.isEmpty() || id <= 0) {
        m_lastError = QStringLiteral("Der Datensatz konnte nicht gelöscht werden, weil Tabelle oder ID ungültig sind.");
        return finish(false, ok);
    }
    return finish(execute(QStringLiteral("DELETE FROM `%1` WHERE `id` = %2").arg(tableNameValue).arg(id),
                          QStringLiteral("Der Datensatz konnte nicht gelöscht werden. Prüfen Sie abhängige Daten")), ok);
}

bool Storage::beginTransaction(bool *ok)
{
    m_lastError.clear();
    return finish(execute(QStringLiteral("START TRANSACTION"),
                          QStringLiteral("Die Datenbanktransaktion konnte nicht gestartet werden")), ok);
}

bool Storage::commit(bool *ok)
{
    m_lastError.clear();
    return finish(execute(QStringLiteral("COMMIT"),
                          QStringLiteral("Die Datenbanktransaktion konnte nicht abgeschlossen werden")), ok);
}

bool Storage::rollback(bool *ok)
{
    m_lastError.clear();
    return finish(execute(QStringLiteral("ROLLBACK"),
                          QStringLiteral("Die Datenbanktransaktion konnte nicht zurückgerollt werden")), ok);
}

QString Storage::tableName(Table table)
{
    switch (table) {
    case Table::Projekt:
        return QStringLiteral("projekt");
    case Table::Taetigkeit:
        return QStringLiteral("taetigkeit");
    case Table::Zeiterfassung:
        return QStringLiteral("zeiterfassung");
    case Table::Block:
        return QStringLiteral("block");
    case Table::Arbeitszeitfenster:
        return QStringLiteral("arbeitszeitfenster");
    case Table::Abwesenheit:
        return QStringLiteral("abwesenheit");
    case Table::Pufferprotokoll:
        return QStringLiteral("pufferprotokoll");
    case Table::Ereignisprotokoll:
        return QStringLiteral("ereignisprotokoll");
    }
    return QString();
}

QSet<QString> Storage::allowedColumns(Table table)
{
    switch (table) {
    case Table::Projekt:
        return {QStringLiteral("name"), QStringLiteral("dauer_stunden"), QStringLiteral("endtermin_spaetest"),
                QStringLiteral("status"), QStringLiteral("erstellt_am")};
    case Table::Taetigkeit:
        return {QStringLiteral("projekt_id"), QStringLiteral("name"), QStringLiteral("geplante_stunden")};
    case Table::Zeiterfassung:
        return {QStringLiteral("taetigkeit_id"), QStringLiteral("art"), QStringLiteral("beginn"), QStringLiteral("ende")};
    case Table::Block:
        return {QStringLiteral("taetigkeit_id"), QStringLiteral("beginn"), QStringLiteral("ende"),
                QStringLiteral("typ"), QStringLiteral("fixiert")};
    case Table::Arbeitszeitfenster:
        return {QStringLiteral("wochentag"), QStringLiteral("beginn"), QStringLiteral("ende")};
    case Table::Abwesenheit:
        return {QStringLiteral("art"), QStringLiteral("von"), QStringLiteral("bis")};
    case Table::Pufferprotokoll:
        return {QStringLiteral("projekt_id"), QStringLiteral("zeitstempel"), QStringLiteral("dauer_stunden"),
                QStringLiteral("endtermin"), QStringLiteral("berechnetes_ende"), QStringLiteral("puffer_stunden")};
    case Table::Ereignisprotokoll:
        return {QStringLiteral("zeitstempel"), QStringLiteral("quelle"), QStringLiteral("ereignis"), QStringLiteral("detail")};
    }
    return {};
}

QList<QVariantMap> Storage::select(const QString &statement)
{
    QList<QVariantMap> rows;
    if (!m_database.isOpen() || mysql_query(m_database.m_handle, statement.toUtf8().constData()) != 0) {
        const QString detail = m_database.isOpen() ? QString::fromUtf8(mysql_error(m_database.m_handle))
                                                   : QStringLiteral("Keine Datenbankverbindung");
        m_lastError = QStringLiteral("Daten konnten nicht gelesen werden. Prüfen Sie die Datenbankverbindung: ") + detail;
        return rows;
    }

    MYSQL_RES *result = mysql_store_result(m_database.m_handle);
    if (result == nullptr) {
        m_lastError = QStringLiteral("Das Datenbankergebnis konnte nicht gelesen werden: ")
            + QString::fromUtf8(mysql_error(m_database.m_handle));
        return rows;
    }

    const unsigned int fieldCount = mysql_num_fields(result);
    MYSQL_FIELD *fields = mysql_fetch_fields(result);
    MYSQL_ROW row = nullptr;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        const unsigned long *lengths = mysql_fetch_lengths(result);
        QVariantMap record;
        for (unsigned int index = 0; index < fieldCount; ++index) {
            const QString key = QString::fromUtf8(fields[index].name);
            if (row[index] == nullptr) {
                record.insert(key, QVariant());
            } else {
                record.insert(key, QString::fromUtf8(row[index], static_cast<qsizetype>(lengths[index])));
            }
        }
        rows.append(record);
    }
    mysql_free_result(result);
    return rows;
}

bool Storage::execute(const QString &statement, const QString &context)
{
    if (!m_database.isOpen() || mysql_query(m_database.m_handle, statement.toUtf8().constData()) != 0) {
        const QString detail = m_database.isOpen() ? QString::fromUtf8(mysql_error(m_database.m_handle))
                                                   : QStringLiteral("Keine Datenbankverbindung");
        m_lastError = context + QStringLiteral(". Prüfen Sie die Daten und die Datenbankverbindung: ") + detail;
        return false;
    }
    return true;
}

std::optional<QString> Storage::sqlValue(const QVariant &value)
{
    if (!value.isValid() || value.isNull()) {
        return QStringLiteral("NULL");
    }

    switch (value.typeId()) {
    case QMetaType::Bool:
        return value.toBool() ? QStringLiteral("1") : QStringLiteral("0");
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return QString::number(value.toLongLong());
    case QMetaType::Double:
        return QString::number(value.toDouble(), 'g', 15);
    case QMetaType::QString:
        return QStringLiteral("'%1'").arg(escape(value.toString()));
    case QMetaType::QDateTime: {
        const QDateTime dateTime = value.toDateTime();
        if (!dateTime.isValid()) {
            m_lastError = QStringLiteral("Ein ungültiger Datum-Zeit-Wert wurde übergeben.");
            return std::nullopt;
        }
        return QStringLiteral("'%1'").arg(dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    }
    case QMetaType::QDate: {
        const QDate date = value.toDate();
        if (!date.isValid()) {
            m_lastError = QStringLiteral("Ein ungültiger Datumswert wurde übergeben.");
            return std::nullopt;
        }
        return QStringLiteral("'%1'").arg(date.toString(QStringLiteral("yyyy-MM-dd")));
    }
    case QMetaType::QTime: {
        const QTime time = value.toTime();
        if (!time.isValid()) {
            m_lastError = QStringLiteral("Ein ungültiger Zeitwert wurde übergeben.");
            return std::nullopt;
        }
        return QStringLiteral("'%1'").arg(time.toString(QStringLiteral("HH:mm:ss")));
    }
    default:
        m_lastError = QStringLiteral("Ein Feld enthält einen nicht unterstützten Datentyp.");
        return std::nullopt;
    }
}

QString Storage::escape(const QString &value) const
{
    if (!m_database.isOpen()) {
        return value;
    }
    const QByteArray input = value.toUtf8();
    QByteArray output;
    output.resize(input.size() * 2 + 1);
    const unsigned long length = mysql_real_escape_string(m_database.m_handle, output.data(), input.constData(),
                                                           static_cast<unsigned long>(input.size()));
    return QString::fromUtf8(output.constData(), static_cast<qsizetype>(length));
}

bool Storage::finish(bool result, bool *ok)
{
    if (ok != nullptr) {
        *ok = result;
    }
    return result;
}

}
