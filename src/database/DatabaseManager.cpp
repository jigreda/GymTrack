#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>
#include <utility>

namespace gymtrack {
namespace database {

namespace {

QString generateConnectionName()
{
    return QStringLiteral("gymtrack_progress_")
            + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

QString DatabaseManager::defaultDatabasePath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (base.isEmpty()) {
        base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }
    if (base.isEmpty()) {
        base = QCoreApplication::applicationDirPath();
    }
    return QDir(base).filePath(QStringLiteral("gymtrack.sqlite"));
}

DatabaseManager::DatabaseManager(QString databasePath, QString connectionName)
    : m_databasePath(std::move(databasePath))
    , m_connectionName(connectionName.isEmpty() ? generateConnectionName()
                                                 : std::move(connectionName))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::fail(const QString &message, QString *error)
{
    m_lastError = message;
    if (error) {
        *error = message;
    }
    return false;
}

bool DatabaseManager::open(QString *error)
{
    m_lastError.clear();

    if (m_databasePath != QStringLiteral(":memory:")) {
        const QFileInfo info(m_databasePath);
        if (!QDir().mkpath(info.absolutePath())) {
            return fail(QStringLiteral("No se pudo crear la carpeta de datos: %1")
                            .arg(info.absolutePath()), error);
        }
    }

    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase existing = QSqlDatabase::database(m_connectionName, false);
            if (existing.isOpen() && existing.databaseName() == m_databasePath) {
                return initializeSchema(error);
            }
            existing.close();
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_databasePath);
    if (!db.open()) {
        return fail(QStringLiteral("No se pudo abrir SQLite: %1")
                        .arg(db.lastError().text()), error);
    }

    if (!initializeSchema(error)) {
        db.close();
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName)
            && QSqlDatabase::database(m_connectionName, false).isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool DatabaseManager::initializeSchema(QString *error)
{
    QSqlDatabase db = database();
    if (!db.isOpen() && !db.open()) {
        return fail(QStringLiteral("No se pudo abrir SQLite: %1")
                        .arg(db.lastError().text()), error);
    }

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        return fail(QStringLiteral("No se pudo activar la integridad referencial: %1")
                        .arg(query.lastError().text()), error);
    }

    if (!db.transaction()) {
        return fail(QStringLiteral("No se pudo iniciar la transacción del esquema: %1")
                        .arg(db.lastError().text()), error);
    }

    auto rollbackFail = [this, &db, error](const QString &mensaje) {
        db.rollback();
        return fail(mensaje, error);
    };

    const QString createEntrenamientos = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS entrenamientos ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "rutina_id TEXT NOT NULL,"
        "rutina_nombre TEXT NOT NULL,"
        "fecha TEXT NOT NULL"
        ")");
    if (!query.exec(createEntrenamientos)) {
        return rollbackFail(QStringLiteral("No se pudo crear la tabla entrenamientos: %1")
                                .arg(query.lastError().text()));
    }

    const QString createSeries = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS series_realizadas ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "entrenamiento_id INTEGER NOT NULL,"
        "ejercicio_id TEXT NOT NULL,"
        "ejercicio_nombre TEXT NOT NULL,"
        "numero_serie INTEGER NOT NULL,"
        "repeticiones INTEGER NOT NULL,"
        "peso_kg REAL NOT NULL,"
        "FOREIGN KEY (entrenamiento_id) REFERENCES entrenamientos(id) ON DELETE CASCADE"
        ")");
    if (!query.exec(createSeries)) {
        return rollbackFail(QStringLiteral("No se pudo crear la tabla series_realizadas: %1")
                                .arg(query.lastError().text()));
    }

    const auto crearIndice = [&query, &rollbackFail](const QString &sql,
                                                     const QString &descripcion) {
        if (!query.exec(sql)) {
            rollbackFail(QStringLiteral("No se pudo crear %1: %2")
                             .arg(descripcion, query.lastError().text()));
            return false;
        }
        return true;
    };
    if (!crearIndice(QStringLiteral(
                         "CREATE INDEX IF NOT EXISTS idx_entrenamientos_fecha ON entrenamientos(fecha)"),
                     QStringLiteral("el índice de fecha"))) {
        return false;
    }
    if (!crearIndice(QStringLiteral(
                         "CREATE INDEX IF NOT EXISTS idx_series_entrenamiento ON series_realizadas(entrenamiento_id)"),
                     QStringLiteral("el índice de entrenamiento"))) {
        return false;
    }
    if (!crearIndice(QStringLiteral(
                         "CREATE INDEX IF NOT EXISTS idx_series_ejercicio ON series_realizadas(ejercicio_id)"),
                     QStringLiteral("el índice de ejercicio"))) {
        return false;
    }

    if (!db.commit()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo confirmar el esquema: %1")
                        .arg(db.lastError().text()), error);
    }
    return true;
}

} // namespace database
} // namespace gymtrack
