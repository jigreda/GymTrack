#include "Database.h"
#include "Sql.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUuid>

namespace gymtrack::persistence {

QString Database::defaultPath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("gymtrack.sqlite"));
}

Database::Database(const QString &path)
    : m_name(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    if (path.isEmpty()) {
        throw std::runtime_error("La ruta de la base de datos está vacía.");
    }
    if (path != QStringLiteral(":memory:")
        && !QDir().mkpath(QFileInfo(path).absolutePath())) {
        throw std::runtime_error("No se pudo crear el directorio de datos.");
    }
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_name);
    m_db.setDatabaseName(path);
    m_db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=5000"));
    try {
        if (!m_db.open()) {
            throw std::runtime_error(m_db.lastError().text().toStdString());
        }
        sql(m_db, QStringLiteral("PRAGMA foreign_keys = ON"));
        migrate();
    } catch (...) {
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_name);
        throw;
    }
}

Database::~Database()
{
    m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_name);
}

void Database::backupTo(const QString &destinationPath) const
{
    const QString trimmed = destinationPath.trimmed();
    if (trimmed.isEmpty() || trimmed == QStringLiteral(":memory:")) {
        throw std::runtime_error("Indica una ruta de archivo válida para el respaldo.");
    }

    const QFileInfo targetInfo(trimmed);
    const QString targetAbs = targetInfo.absoluteFilePath();
    if (m_db.databaseName() != QStringLiteral(":memory:")) {
        const QString sourceAbs = QFileInfo(m_db.databaseName()).absoluteFilePath();
        if (sourceAbs == targetAbs) {
            throw std::runtime_error("El respaldo no puede sobrescribir la base de datos activa.");
        }
    }

    if (!QDir().mkpath(targetInfo.absolutePath())) {
        throw std::runtime_error("No se pudo crear el directorio destino para el respaldo.");
    }

    // VACUUM INTO crea una instantánea consistente y compactada en caliente.
    const QString tempPath = targetAbs + QStringLiteral(".tmp-")
            + QUuid::createUuid().toString(QUuid::WithoutBraces);
    try {
        sql(m_db, QStringLiteral("VACUUM INTO ?"), {tempPath});
    } catch (...) {
        QFile::remove(tempPath);
        throw;
    }

    if (QFile::exists(targetAbs) && !QFile::remove(targetAbs)) {
        QFile::remove(tempPath);
        throw std::runtime_error("No se pudo reemplazar el archivo de respaldo existente.");
    }
    if (!QFile::rename(tempPath, targetAbs)) {
        QFile::remove(tempPath);
        throw std::runtime_error("No se pudo finalizar el archivo de respaldo.");
    }
}

void Database::migrate()
{
    Transaction transaction(m_db);
    auto versionQuery = sql(m_db, QStringLiteral("PRAGMA user_version"));
    versionQuery.next();
    const int version = versionQuery.value(0).toInt();
    versionQuery.finish();
    if (version > 1) {
        throw std::runtime_error("Esta base requiere una versión más reciente de GymTrack.");
    }
    if (version == 0) {
        const QStringList statements = {
            QStringLiteral("CREATE TABLE users (id INTEGER PRIMARY KEY CHECK(id=1), name TEXT NOT NULL CHECK(length(trim(name))>0))"),
            QStringLiteral("INSERT INTO users VALUES(1, 'Usuario local')"),
            QStringLiteral(
                "CREATE TABLE exercises ("
                "id TEXT PRIMARY KEY NOT NULL CHECK(length(id)>0),"
                "name TEXT NOT NULL CHECK(length(trim(name))>0),"
                "muscle_group INTEGER NOT NULL CHECK(muscle_group BETWEEN 1 AND 11),"
                "category TEXT NOT NULL CHECK(category IN ('push','pull','legs')),"
                "description TEXT NOT NULL DEFAULT '',"
                "archived INTEGER NOT NULL DEFAULT 0 CHECK(archived IN (0,1)))"),
            QStringLiteral(
                "CREATE TABLE routines (id TEXT PRIMARY KEY NOT NULL CHECK(length(id)>0),"
                "user_id INTEGER NOT NULL REFERENCES users(id),"
                "name TEXT NOT NULL CHECK(length(trim(name))>0), description TEXT NOT NULL DEFAULT '',"
                "category TEXT NOT NULL CHECK(category IN ('push','pull','legs','fullbody')),"
                "archived INTEGER NOT NULL DEFAULT 0 CHECK(archived IN (0,1)))"),
            QStringLiteral(
                "CREATE TABLE routine_exercises (routine_id TEXT NOT NULL REFERENCES routines(id) ON DELETE CASCADE,"
                "exercise_id TEXT NOT NULL REFERENCES exercises(id),"
                "position INTEGER NOT NULL CHECK(position>=0),"
                "sets INTEGER NOT NULL CHECK(sets BETWEEN 1 AND 10),"
                "reps INTEGER NOT NULL CHECK(reps BETWEEN 1 AND 50),"
                "weight_grams INTEGER NOT NULL CHECK(weight_grams BETWEEN 0 AND 500000),"
                "PRIMARY KEY(routine_id, exercise_id), UNIQUE(routine_id, position))"),
            QStringLiteral(
                "CREATE TABLE workouts (id TEXT PRIMARY KEY NOT NULL CHECK(length(id)>0),"
                "user_id INTEGER NOT NULL REFERENCES users(id),"
                "date TEXT NOT NULL CHECK(length(date)=10 AND date(date) IS NOT NULL AND date(date)=date),"
                "routine_id TEXT REFERENCES routines(id),"
                "routine_name TEXT NOT NULL, notes TEXT NOT NULL DEFAULT '')"),
            QStringLiteral(
                "CREATE TABLE workout_exercises (id TEXT PRIMARY KEY NOT NULL,"
                "workout_id TEXT NOT NULL REFERENCES workouts(id) ON DELETE CASCADE,"
                "exercise_id TEXT NOT NULL REFERENCES exercises(id), exercise_name TEXT NOT NULL,"
                "position INTEGER NOT NULL CHECK(position>=0),"
                "UNIQUE(workout_id, position), UNIQUE(workout_id, exercise_id))"),
            QStringLiteral(
                "CREATE TABLE workout_sets (workout_exercise_id TEXT NOT NULL REFERENCES workout_exercises(id) ON DELETE CASCADE,"
                "set_number INTEGER NOT NULL CHECK(set_number BETWEEN 1 AND 100),"
                "reps INTEGER NOT NULL CHECK(reps BETWEEN 1 AND 1000),"
                "weight_grams INTEGER NOT NULL CHECK(weight_grams BETWEEN 0 AND 500000),"
                "PRIMARY KEY(workout_exercise_id, set_number))"),
            QStringLiteral("CREATE INDEX workouts_by_date ON workouts(user_id, date)"),
            QStringLiteral("CREATE INDEX workout_exercises_by_exercise ON workout_exercises(exercise_id)"),
            QStringLiteral("CREATE TABLE app_metadata (key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
            QStringLiteral("PRAGMA user_version = 1")
        };
        for (const auto &statement : statements) {
            sql(m_db, statement);
        }
    }
    transaction.commit();
}

} // namespace gymtrack::persistence
