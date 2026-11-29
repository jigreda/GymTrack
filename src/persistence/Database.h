#pragma once

#include <QSqlDatabase>
#include <QString>

namespace gymtrack::persistence {

// Una conexión por instancia, usada únicamente desde el hilo que la crea.
class Database
{
public:
    explicit Database(const QString &path);
    ~Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    QSqlDatabase connection() const { return m_db; }
    void backupTo(const QString &destinationPath) const;
    static QString defaultPath();

private:
    void migrate();
    QString m_name;
    QSqlDatabase m_db;
};

} // namespace gymtrack::persistence
