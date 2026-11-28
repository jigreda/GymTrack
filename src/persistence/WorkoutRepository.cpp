#include "WorkoutRepository.h"
#include "Sql.h"

#include <QSet>
#include <QMap>
#include <QUuid>

namespace gymtrack::persistence {
using namespace core;
namespace {
QString text(const QString &value) { return value.isNull() ? QStringLiteral("") : value; }
}

QVector<Workout> WorkoutRepository::all() const
{
    QVector<Workout> result;
    auto query = sql(m_db, QStringLiteral(
        "SELECT id,date,routine_id,routine_name,notes FROM workouts WHERE user_id=1 ORDER BY date DESC,rowid DESC"));
    while (query.next()) {
        Workout workout{query.value(0).toString(), QDate::fromString(query.value(1).toString(), Qt::ISODate),
            query.value(2).toString(), query.value(3).toString(), query.value(4).toString(), {}};
        auto exercises = sql(m_db, QStringLiteral(
            "SELECT id,exercise_id,exercise_name FROM workout_exercises WHERE workout_id=? ORDER BY position"), {workout.id});
        while (exercises.next()) {
            WorkoutExercise exercise{exercises.value(1).toString(), exercises.value(2).toString(), {}};
            auto sets = sql(m_db, QStringLiteral(
                "SELECT set_number,reps,weight_grams FROM workout_sets WHERE workout_exercise_id=? ORDER BY set_number"),
                {exercises.value(0)});
            while (sets.next()) {
                exercise.sets.append({sets.value(0).toInt(), sets.value(1).toInt(), sets.value(2).toLongLong()});
            }
            workout.exercises.append(exercise);
        }
        result.append(workout);
    }
    return result;
}

void WorkoutRepository::save(const Workout &workout)
{
    if (workout.id.isEmpty() || !workout.date.isValid() || workout.exercises.isEmpty()) {
        throw std::runtime_error("El entrenamiento necesita fecha válida y al menos una serie.");
    }
    Transaction transaction(m_db);
    auto old = sql(m_db, QStringLiteral("SELECT routine_id,routine_name FROM workouts WHERE id=? AND user_id=1"), {workout.id});
    const bool editing = old.next();
    const QString oldRoutine = editing ? old.value(0).toString() : QString();
    QString routineName = editing ? old.value(1).toString() : QStringLiteral("Entrenamiento libre");
    old.finish();
    if (editing && oldRoutine != workout.routineId) {
        throw std::runtime_error("No se puede cambiar la rutina de un entrenamiento histórico.");
    }
    if (!editing && !workout.routineId.isEmpty()) {
        auto routine = sql(m_db, QStringLiteral("SELECT name FROM routines WHERE id=? AND user_id=1 AND archived=0"), {workout.routineId});
        if (!routine.next()) throw std::runtime_error("La rutina ya no está disponible.");
        routineName = routine.value(0).toString();
        routine.finish();
    }

    QMap<QString, QString> previousNames;
    if (editing) {
        auto names = sql(m_db, QStringLiteral(
            "SELECT exercise_id,exercise_name FROM workout_exercises WHERE workout_id=?"), {workout.id});
        while (names.next()) previousNames.insert(names.value(0).toString(), names.value(1).toString());
    }
    sql(m_db, QStringLiteral(
        "INSERT INTO workouts(id,user_id,date,routine_id,routine_name,notes) VALUES(?,1,?,?,?,?) "
        "ON CONFLICT(id) DO UPDATE SET date=excluded.date,notes=excluded.notes"),
        {workout.id, workout.date.toString(Qt::ISODate),
         workout.routineId.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(workout.routineId),
         routineName, text(workout.notes)});
    sql(m_db, QStringLiteral("DELETE FROM workout_exercises WHERE workout_id=?"), {workout.id});
    int position = 0;
    for (const auto &exercise : workout.exercises) {
        auto catalog = sql(m_db, QStringLiteral("SELECT name,archived FROM exercises WHERE id=?"), {exercise.exerciseId});
        if (!catalog.next() || exercise.sets.isEmpty()) {
            throw std::runtime_error("Cada ejercicio necesita existir y contener al menos una serie.");
        }
        const bool historical = previousNames.contains(exercise.exerciseId);
        if (catalog.value(1).toBool() && !historical) {
            throw std::runtime_error("No se pueden agregar ejercicios archivados.");
        }
        const QString name = historical ? previousNames.value(exercise.exerciseId) : catalog.value(0).toString();
        catalog.finish();
        if (!historical && !workout.routineId.isEmpty()) {
            auto member = sql(m_db, QStringLiteral(
                "SELECT 1 FROM routine_exercises WHERE routine_id=? AND exercise_id=?"), {workout.routineId, exercise.exerciseId});
            if (!member.next()) throw std::runtime_error("El ejercicio no pertenece a la rutina elegida.");
            member.finish();
        }
        const QString exerciseRow = QUuid::createUuid().toString(QUuid::WithoutBraces);
        sql(m_db, QStringLiteral("INSERT INTO workout_exercises VALUES(?,?,?,?,?)"),
            {exerciseRow, workout.id, exercise.exerciseId, name, position++});
        for (const auto &set : exercise.sets) {
            sql(m_db, QStringLiteral("INSERT INTO workout_sets VALUES(?,?,?,?)"),
                {exerciseRow, set.number, set.reps, set.weightGrams});
        }
    }
    transaction.commit();
}

void WorkoutRepository::remove(const QString &id)
{
    auto query = sql(m_db, QStringLiteral("DELETE FROM workouts WHERE id=? AND user_id=1"), {id});
    if (query.numRowsAffected() != 1) throw std::runtime_error("El entrenamiento ya no existe.");
}

} // namespace gymtrack::persistence
