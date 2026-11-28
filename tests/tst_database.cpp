#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "persistence/Database.h"
#include "persistence/Sql.h"
#include "core/GymSession.h"

using namespace gymtrack::persistence;

class DatabaseTest : public QObject
{
    Q_OBJECT
private slots:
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
};

QTEST_GUILESS_MAIN(DatabaseTest)
#include "tst_database.moc"
