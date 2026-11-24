#pragma once

#include <QSqlDatabase>
#include <QString>

namespace gymtrack {
namespace database {

/* Conexión SQLite local y esquema del módulo de progreso. */
class DatabaseManager
{
public:
    static QString defaultDatabasePath();

    explicit DatabaseManager(QString databasePath = defaultDatabasePath(),
                             QString connectionName = QString());
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool open(QString *error = nullptr);
    void close();
    bool isOpen() const;

    QSqlDatabase database() const;
    QString databasePath() const { return m_databasePath; }
    QString connectionName() const { return m_connectionName; }
    QString lastError() const { return m_lastError; }

private:
    bool initializeSchema(QString *error = nullptr);
    bool fail(const QString &message, QString *error);

    QString m_databasePath;
    QString m_connectionName;
    QString m_lastError;
};

} // namespace database
} // namespace gymtrack
