#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "persistence/Database.h"
#include "persistence/Sql.h"
#include "core/GymSession.h"
#include <limits>

using namespace gymtrack::persistence;

class DatabaseTest : public QObject
{
    Q_OBJECT
private slots:
    void invalidWorkouts_data()
    {
        QTest::addColumn<QString>("kind");
        for (const auto &kind : {"empty", "date", "missing", "no_sets", "negative_weight",
                                "large_weight", "zero_reps", "zero_number", "duplicate_number", "duplicate_exercise"}) {
            QTest::newRow(kind) << QString::fromLatin1(kind);
        }
    }
    void invalidWorkouts()
    {
        using namespace gymtrack::core;
        QFETCH(QString, kind);
        GymSession session;
        Workout workout{QStringLiteral("invalid"), QDate::currentDate(), {}, {}, {},
            {{QStringLiteral("1"), {}, {{1, 10, 60000}}}}};
        if (kind == QStringLiteral("empty")) workout.exercises.clear();
        if (kind == QStringLiteral("date")) workout.date = QDate();
        if (kind == QStringLiteral("missing")) workout.exercises[0].exerciseId = QStringLiteral("missing");
        if (kind == QStringLiteral("no_sets")) workout.exercises[0].sets.clear();
        if (kind == QStringLiteral("negative_weight")) workout.exercises[0].sets[0].weightGrams = -1;
        if (kind == QStringLiteral("large_weight")) workout.exercises[0].sets[0].weightGrams = 500001;
        if (kind == QStringLiteral("zero_reps")) workout.exercises[0].sets[0].reps = 0;
        if (kind == QStringLiteral("zero_number")) workout.exercises[0].sets[0].number = 0;
        if (kind == QStringLiteral("duplicate_number")) workout.exercises[0].sets.append(workout.exercises[0].sets[0]);
        if (kind == QStringLiteral("duplicate_exercise")) workout.exercises.append(workout.exercises.first());
        QSignalSpy changed(&session, &GymSession::workoutsChanged);
        QSignalSpy errors(&session, &GymSession::operationFailed);
        QVERIFY(!session.upsertWorkout(workout));
        QVERIFY(session.workouts().isEmpty());
        QVERIFY(!session.lastError().isEmpty());
        QCOMPARE(changed.count(), 0);
        QCOMPARE(errors.count(), 1);
    }
    void invalidRoutines_data()
    {
        QTest::addColumn<QString>("kind");
        for (const auto &kind : {"name", "category", "exercise", "duplicate", "sets", "reps", "weight", "nan"}) {
            QTest::newRow(kind) << QString::fromLatin1(kind);
        }
    }
    void invalidRoutines()
    {
        using namespace gymtrack::core;
        QFETCH(QString, kind);
        GymSession session;
        auto routine = RoutineCatalog::demoRoutines().first();
        if (kind == QStringLiteral("name")) routine.name = QStringLiteral("  ");
        if (kind == QStringLiteral("category")) routine.category = TrainingCategory::All;
        if (kind == QStringLiteral("exercise")) routine.exercises[0].exerciseId = QStringLiteral("3");
        if (kind == QStringLiteral("duplicate")) routine.exercises.append(routine.exercises.first());
        if (kind == QStringLiteral("sets")) routine.exercises[0].sets = 0;
        if (kind == QStringLiteral("reps")) routine.exercises[0].reps = 0;
        if (kind == QStringLiteral("weight")) routine.exercises[0].weightKg = -0.001;
        if (kind == QStringLiteral("nan")) routine.exercises[0].weightKg = std::numeric_limits<double>::quiet_NaN();
        QSignalSpy changed(&session, &GymSession::routinesChanged);
        QVERIFY(!session.upsertRoutine(routine));
        QCOMPARE(session.routineCount(), 0);
        QCOMPARE(changed.count(), 0);
    }
    void cannotRecordForeignOrArchivedExercises()
    {
        using namespace gymtrack::core;
        GymSession session;
        const auto routine = RoutineCatalog::demoRoutines().first();
        QVERIFY(session.upsertRoutine(routine));
        Workout workout{QStringLiteral("foreign"), QDate::currentDate(), routine.id, {}, {},
            {{QStringLiteral("3"), {}, {{1, 10, 10000}}}}};
        QVERIFY(!session.upsertWorkout(workout));
        workout.exercises[0].exerciseId = QStringLiteral("1");
        QVERIFY(session.archiveExercise(QStringLiteral("1")));
        QVERIFY(!session.upsertWorkout(workout));
        QVERIFY(session.workouts().isEmpty());
    }
    void cascadeDeletionAndIntegrity()
    {
        using namespace gymtrack::core;
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("cascade.sqlite"));
        {
            GymSession session(path);
            Workout workout{QStringLiteral("cascade"), QDate::currentDate(), {}, {}, {},
                {{QStringLiteral("1"), {}, {{1, 10, 60000}}}}};
            QVERIFY(session.upsertWorkout(workout));
            QVERIFY(session.removeWorkout(workout.id));
        }
        Database database(path);
        auto db = database.connection();
        for (const auto &table : {"workouts", "workout_exercises", "workout_sets"}) {
            auto count = sql(db, QStringLiteral("SELECT count(*) FROM ") + QString::fromLatin1(table));
            QVERIFY(count.next());
            QCOMPARE(count.value(0).toInt(), 0);
        }
        auto integrity = sql(db, QStringLiteral("PRAGMA integrity_check"));
        QVERIFY(integrity.next());
        QCOMPARE(integrity.value(0).toString(), QStringLiteral("ok"));
        auto foreign = sql(db, QStringLiteral("PRAGMA foreign_key_check"));
        QVERIFY(!foreign.next());
    }
    void failedMigrationRollsBack()
    {
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("legacy.sqlite"));
        const QString name = QStringLiteral("legacy-setup");
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            db.setDatabaseName(path);
            QVERIFY(db.open());
            sql(db, QStringLiteral("CREATE TABLE exercises (legacy TEXT)"));
            sql(db, QStringLiteral("INSERT INTO exercises VALUES('no reemplazar')"));
        }
        QSqlDatabase::removeDatabase(name);
        QVERIFY_EXCEPTION_THROWN(Database database(path), std::runtime_error);
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            db.setDatabaseName(path);
            QVERIFY(db.open());
            auto value = sql(db, QStringLiteral("SELECT legacy FROM exercises"));
            QVERIFY(value.next());
            QCOMPARE(value.value(0).toString(), QStringLiteral("no reemplazar"));
            auto tables = sql(db, QStringLiteral("SELECT name FROM sqlite_master WHERE name='users'"));
            QVERIFY(!tables.next());
            auto version = sql(db, QStringLiteral("PRAGMA user_version"));
            QVERIFY(version.next());
            QCOMPARE(version.value(0).toInt(), 0);
        }
        QSqlDatabase::removeDatabase(name);
    }
    void workoutRoundTripAndSnapshots()
    {
        using namespace gymtrack::core;
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("workouts.sqlite"));
        const QString id = QStringLiteral("session-1");
        {
            GymSession session(path);
            const auto routine = RoutineCatalog::demoRoutines().first();
            QVERIFY(session.upsertRoutine(routine));
            Workout workout{id, QDate(2026, 11, 20), routine.id, {}, QStringLiteral("Primera"),
                {{QStringLiteral("1"), {}, {{1, 10, 60000}, {2, 8, 62500}}},
                 {QStringLiteral("push-02"), {}, {{1, 10, 40000}}}}};
            QVERIFY2(session.upsertWorkout(workout), qPrintable(session.lastError()));
            QCOMPARE(session.workouts().size(), 1);
            QSignalSpy spy(&session, &GymSession::workoutsChanged);
            auto invalid = workout;
            invalid.exercises[0].sets.append({2, 5, 65000});
            QVERIFY(!session.upsertWorkout(invalid));
            QCOMPARE(spy.count(), 0);
            QCOMPARE(session.findWorkout(id)->exercises[0].sets.size(), 2);
            auto renamed = *session.findExercise(QStringLiteral("1"));
            renamed.name = QStringLiteral("Nombre nuevo");
            QVERIFY(session.upsertExercise(renamed));
            QVERIFY(session.archiveExercise(renamed.id));
            QVERIFY(session.removeRoutine(routine.id));
        }
        GymSession reopened(path);
        const auto *stored = reopened.findWorkout(id);
        QVERIFY(stored);
        QCOMPARE(stored->routineName, QStringLiteral("Push"));
        QCOMPARE(stored->exercises.first().exerciseName, QStringLiteral("Press de banca"));
        QCOMPARE(stored->exercises.first().sets.last().weightGrams, qint64(62500));
        auto edited = *stored;
        edited.exercises.first().sets.first().reps = 9;
        QVERIFY2(reopened.upsertWorkout(edited), qPrintable(reopened.lastError()));
        QCOMPARE(reopened.findWorkout(id)->exercises.first().exerciseName, QStringLiteral("Press de banca"));
        QVERIFY(reopened.removeWorkout(id));
        QVERIFY(reopened.workouts().isEmpty());
    }
    void catalogPersistsAndRollsBack()
    {
        using namespace gymtrack::core;
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("catalog.sqlite"));
        QString id;
        int size = 0;
        {
            GymSession session(path);
            QCOMPARE(session.routineCount(), 0);
            size = session.exercises().size();
            Exercise exercise{QStringLiteral("custom"), QStringLiteral("Prueba ' SQL"),
                MuscleGroup::Chest, QString(), TrainingCategory::Push};
            QVERIFY2(session.upsertExercise(exercise), qPrintable(session.lastError()));
            Routine routine = RoutineBuilder::createEmpty(QStringLiteral("Personal"), {}, TrainingCategory::Push);
            routine.exercises.append({exercise.id, 3, 10, 12.125});
            id = routine.id;
            QVERIFY2(session.upsertRoutine(routine), qPrintable(session.lastError()));
            QSignalSpy changed(&session, &GymSession::routinesChanged);
            routine.exercises.append({QStringLiteral("missing"), 3, 10, 20});
            QVERIFY(!session.upsertRoutine(routine));
            QCOMPARE(changed.count(), 0);
            QCOMPARE(session.findRoutine(id)->exercises.size(), 1);
        }
        GymSession reopened(path);
        QCOMPARE(reopened.exercises().size(), size + 1);
        QCOMPARE(reopened.findExercise(QStringLiteral("custom"))->name, QStringLiteral("Prueba ' SQL"));
        QVERIFY(reopened.findRoutine(id));
        QCOMPARE(reopened.findRoutine(id)->exercises.first().weightKg, 12.125);
        QVERIFY(reopened.archiveExercise(QStringLiteral("custom")));
        QCOMPARE(reopened.filterExercises().size(), size);
        QCOMPARE(reopened.findRoutine(id)->exercises.size(), 1);
        // Mantener una referencia archivada existente es válido, agregar otra no.
        const auto kept = *reopened.findRoutine(id);
        QVERIFY(reopened.upsertRoutine(kept));
        auto newRoutine = kept;
        newRoutine.id = QStringLiteral("another");
        QVERIFY(!reopened.upsertRoutine(newRoutine));
        const auto active = reopened.filterExercises();
        Routine personal = RoutineBuilder::createEmpty(QStringLiteral("Manual"), {}, TrainingCategory::Push);
        QVERIFY(!RoutineBuilder::canAdd(personal, QStringLiteral("custom"), reopened.exercises()));
        QVERIFY(RoutineBuilder::availableExercises(personal, {}, reopened.exercises()).size() > 0);
        QVERIFY(!active.isEmpty());
        QVERIFY(reopened.removeRoutine(id));
        QVERIFY(!reopened.findRoutine(id));
        QVERIFY(!reopened.upsertRoutine(kept));
    }
    void schemaAndReopen()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("nested/test.sqlite"));
        {
            Database database(path);
            auto db = database.connection();
            auto version = sql(db, QStringLiteral("PRAGMA user_version"));
            QVERIFY(version.next());
            QCOMPARE(version.value(0).toInt(), 1);
            auto foreignKeys = sql(db, QStringLiteral("PRAGMA foreign_keys"));
            QVERIFY(foreignKeys.next());
            QCOMPARE(foreignKeys.value(0).toInt(), 1);
            auto users = sql(db, QStringLiteral("SELECT count(*) FROM users"));
            QVERIFY(users.next());
            QCOMPARE(users.value(0).toInt(), 1);
        }
        Database reopened(path);
        auto users = sql(reopened.connection(), QStringLiteral("SELECT count(*) FROM users"));
        QVERIFY(users.next());
        QCOMPARE(users.value(0).toInt(), 1);
        QVERIFY_EXCEPTION_THROWN(sql(reopened.connection(),
            QStringLiteral("INSERT INTO routines VALUES('bad',99,'Bad','','push',0)")), std::runtime_error);
    }
    void rejectsFutureSchema()
    {
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("future.sqlite"));
        {
            Database database(path);
            sql(database.connection(), QStringLiteral("PRAGMA user_version=99"));
        }
        QVERIFY_EXCEPTION_THROWN(Database database(path), std::runtime_error);
    }
    void sqliteDriverAvailable()
    {
        QVERIFY(QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")));
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("probe"));
            db.setDatabaseName(QStringLiteral(":memory:"));
            QVERIFY(db.open());
            QSqlQuery query(db);
            QVERIFY(query.exec(QStringLiteral("SELECT sqlite_version()")));
            QVERIFY(query.next());
            QVERIFY(!query.value(0).toString().isEmpty());
        }
        QSqlDatabase::removeDatabase(QStringLiteral("probe"));
    }
    void hotBackupCreatesConsistentReopenableCopy()
    {
        using namespace gymtrack::core;
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString livePath = directory.filePath(QStringLiteral("live.sqlite"));
        const QString backupPath = directory.filePath(QStringLiteral("backups/copy.sqlite"));

        {
            GymSession session(livePath);
            QVERIFY(session.updateUserName(QStringLiteral("Wilber")));
            const Routine push = RoutineCatalog::demoRoutines().first();
            QVERIFY(session.upsertRoutine(push));
            Workout workout{QStringLiteral("w-backup"), QDate(2026, 11, 29), push.id, {}, QStringLiteral("Respaldo"),
                {{QStringLiteral("1"), {}, {{1, 8, 70000}}}}};
            QVERIFY(session.upsertWorkout(workout));

            // No debe permitir sobrescribir la base activa ni usar rutas inválidas.
            QVERIFY(!session.backupDatabase(livePath));
            QVERIFY(!session.backupDatabase(QStringLiteral("   ")));
            QVERIFY(!session.backupDatabase(QStringLiteral(":memory:")));

            // Respaldo en caliente con la sesión abierta y reemplazo posterior.
            QVERIFY2(session.backupDatabase(backupPath), qPrintable(session.lastError()));
            QVERIFY2(session.backupDatabase(backupPath), qPrintable(session.lastError()));
        }

        // Comprobar integridad SQLite y datos completos en la copia.
        {
            Database copyDb(backupPath);
            auto integrity = sql(copyDb.connection(), QStringLiteral("PRAGMA integrity_check"));
            QVERIFY(integrity.next());
            QCOMPARE(integrity.value(0).toString(), QStringLiteral("ok"));
            auto foreign = sql(copyDb.connection(), QStringLiteral("PRAGMA foreign_key_check"));
            QVERIFY(!foreign.next());
        }

        GymSession restored(backupPath);
        QCOMPARE(restored.userName(), QStringLiteral("Wilber"));
        QCOMPARE(restored.routineCount(), 1);
        QCOMPARE(restored.workouts().size(), 1);
        QCOMPARE(restored.workouts().first().id, QStringLiteral("w-backup"));
        QCOMPARE(restored.workouts().first().exercises.first().sets.first().weightGrams, qint64(70000));
    }
};

QTEST_GUILESS_MAIN(DatabaseTest)
#include "tst_database.moc"
