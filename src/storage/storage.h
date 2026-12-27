#pragma once

#include "storage/database.h"

#include <QList>
#include <QSet>
#include <QVariantMap>

#include <optional>

namespace lk::storage {

enum class Table {
    Projekt,
    Taetigkeit,
    Zeiterfassung,
    Block,
    Arbeitszeitfenster,
    Abwesenheit,
    Pufferprotokoll,
    Ereignisprotokoll
};

class Storage
{
public:
    explicit Storage(DatabaseConfig config);

    bool initialize();
    bool isOpen() const;
    QString lastError() const;

    QList<QVariantMap> list(Table table, bool *ok = nullptr);
    std::optional<QVariantMap> get(Table table, Id id, bool *ok = nullptr);
    int insert(Table table, const QVariantMap &values, bool *ok = nullptr);
    bool update(Table table, Id id, const QVariantMap &values, bool *ok = nullptr);
    bool remove(Table table, Id id, bool *ok = nullptr);
    bool beginTransaction(bool *ok = nullptr);
    bool commit(bool *ok = nullptr);
    bool rollback(bool *ok = nullptr);

private:
    static QString tableName(Table table);
    static QSet<QString> allowedColumns(Table table);
    QList<QVariantMap> select(const QString &statement);
    bool execute(const QString &statement, const QString &context);
    std::optional<QString> sqlValue(const QVariant &value);
    QString escape(const QString &value) const;
    bool finish(bool result, bool *ok);

    Database m_database;
    QString m_lastError;
};

}
