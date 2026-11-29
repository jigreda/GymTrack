#include "CatalogRepository.h"
#include "Sql.h"

#include <QSet>
#include <cmath>

namespace gymtrack::persistence {
using namespace core;

void CatalogRepository::seedExercises()
{
    Transaction transaction(m_db);
    auto marker = sql(m_db, QStringLiteral("SELECT value FROM app_metadata WHERE key='exercise_seed'"));
    const bool seeded = marker.next();
    marker.finish();
    if (!seeded) {
        for (const auto &exercise : ExerciseCatalog::all()) {
            saveExercise(exercise);
        }
        sql(m_db, QStringLiteral("INSERT INTO app_metadata VALUES('exercise_seed','1')"));
    }
    transaction.commit();
}

QString CatalogRepository::localUserName() const
{
    auto query = sql(m_db, QStringLiteral("SELECT name FROM users WHERE id=1"));
    if (query.next()) {
        return query.value(0).toString();
    }
    return QStringLiteral("Usuario local");
}

void CatalogRepository::updateLocalUserName(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 80) {
        throw std::runtime_error("El nombre del perfil debe tener entre 1 y 80 caracteres.");
    }
    auto query = sql(m_db, QStringLiteral("UPDATE users SET name=? WHERE id=1"), {trimmed});
    if (query.numRowsAffected() != 1) {
        throw std::runtime_error("No se pudo actualizar el perfil local.");
    }
}

QVector<Exercise> CatalogRepository::exercises() const
{
    QVector<Exercise> result;
    auto query = sql(m_db, QStringLiteral(
        "SELECT id,name,muscle_group,description,category,archived FROM exercises ORDER BY rowid"));
    while (query.next()) {
        result.append({query.value(0).toString(), query.value(1).toString(),
            static_cast<MuscleGroup>(query.value(2).toInt()), query.value(3).toString(),
            categoryFromKey(query.value(4).toString()), query.value(5).toBool()});
    }
    return result;
}

void CatalogRepository::saveExercise(const Exercise &exercise)
{
    const QString error = ExerciseCatalog::validationError(exercise);
    if (!error.isEmpty()) {
        throw std::runtime_error(error.toStdString());
    }
    // No cambiar la categoría de un ejercicio de una rutina PPL incompatible.
    auto uses = sql(m_db, QStringLiteral(
        "SELECT 1 FROM routine_exercises re JOIN routines r ON r.id=re.routine_id "
        "WHERE re.exercise_id=? AND r.archived=0 AND r.category NOT IN ('fullbody',?) LIMIT 1"),
        {exercise.id, categoryKey(exercise.category)});
    const bool incompatible = uses.next();
    uses.finish();
    if (incompatible) {
        throw std::runtime_error("Quita el ejercicio de las rutinas incompatibles antes de cambiar su categoría.");
    }
    sql(m_db, QStringLiteral(
        "INSERT INTO exercises(id,name,muscle_group,description,category,archived) VALUES(?,?,?,?,?,?) "
        "ON CONFLICT(id) DO UPDATE SET name=excluded.name,muscle_group=excluded.muscle_group,"
        "description=excluded.description,category=excluded.category,archived=excluded.archived"),
        {exercise.id, exercise.name.trimmed(), static_cast<int>(exercise.muscleGroup),
         exercise.description.isNull() ? QStringLiteral("") : exercise.description,
         categoryKey(exercise.category), exercise.archived ? 1 : 0});
}

void CatalogRepository::archiveExercise(const QString &id)
{
    auto query = sql(m_db, QStringLiteral("UPDATE exercises SET archived=1 WHERE id=? AND archived=0"), {id});
    if (query.numRowsAffected() != 1) {
        throw std::runtime_error("El ejercicio ya no está disponible.");
    }
}

void CatalogRepository::restoreExercise(const QString &id)
{
    auto query = sql(m_db, QStringLiteral("UPDATE exercises SET archived=0 WHERE id=? AND archived=1"), {id});
    if (query.numRowsAffected() != 1) {
        throw std::runtime_error("El ejercicio no está archivado o no existe.");
    }
}

QVector<Routine> CatalogRepository::routines() const
{
    QVector<Routine> result;
    auto query = sql(m_db, QStringLiteral(
        "SELECT id,name,description,category FROM routines WHERE user_id=1 AND archived=0 ORDER BY rowid"));
    while (query.next()) {
        Routine routine{query.value(0).toString(), query.value(1).toString(),
            query.value(2).toString(), categoryFromKey(query.value(3).toString()), {}};
        auto items = sql(m_db, QStringLiteral(
            "SELECT exercise_id,sets,reps,weight_grams FROM routine_exercises WHERE routine_id=? ORDER BY position"),
            {routine.id});
        while (items.next()) {
            routine.exercises.append({items.value(0).toString(), items.value(1).toInt(),
                items.value(2).toInt(), items.value(3).toLongLong() / 1000.0});
        }
        result.append(routine);
    }
    return result;
}

void CatalogRepository::saveRoutine(const Routine &routine)
{
    const QString error = RoutineBuilder::validationError(routine);
    if (!error.isEmpty() || routine.id.isEmpty()) {
        throw std::runtime_error(error.isEmpty() ? "La rutina necesita un identificador." : error.toStdString());
    }
    Transaction transaction(m_db);
    auto current = sql(m_db, QStringLiteral("SELECT archived FROM routines WHERE id=?"), {routine.id});
    if (current.next() && current.value(0).toBool()) {
        throw std::runtime_error("La rutina está archivada. Crea una rutina nueva para volver a utilizarla.");
    }
    current.finish();
    QSet<QString> previousExercises;
    auto previous = sql(m_db, QStringLiteral("SELECT exercise_id FROM routine_exercises WHERE routine_id=?"), {routine.id});
    while (previous.next()) previousExercises.insert(previous.value(0).toString());
    previous.finish();
    sql(m_db, QStringLiteral(
        "INSERT INTO routines(id,user_id,name,description,category) VALUES(?,1,?,?,?) "
        "ON CONFLICT(id) DO UPDATE SET name=excluded.name,description=excluded.description,category=excluded.category"),
        {routine.id, routine.name.trimmed(),
         routine.description.isNull() ? QStringLiteral("") : routine.description, categoryKey(routine.category)});
    // Guardar una copia completa, sin modificaciones parciales.
    sql(m_db, QStringLiteral("DELETE FROM routine_exercises WHERE routine_id=?"), {routine.id});
    int position = 0;
    for (const auto &item : routine.exercises) {
        if (!std::isfinite(item.weightKg) || item.weightKg < 0 || item.weightKg > 500) {
            throw std::runtime_error("El peso objetivo debe estar entre 0 y 500 kg.");
        }
        auto exercise = sql(m_db, QStringLiteral("SELECT category,archived FROM exercises WHERE id=?"), {item.exerciseId});
        if (!exercise.next() || (routine.category != TrainingCategory::FullBody
            && exercise.value(0).toString() != categoryKey(routine.category))
            || (exercise.value(1).toBool() && !previousExercises.contains(item.exerciseId))) {
            throw std::runtime_error("Hay ejercicios inexistentes o incompatibles con la categoría.");
        }
        exercise.finish();
        sql(m_db, QStringLiteral(
            "INSERT INTO routine_exercises VALUES(?,?,?,?,?,?)"),
            {routine.id, item.exerciseId, position++, item.sets, item.reps, qRound64(item.weightKg * 1000)});
    }
    transaction.commit();
}

void CatalogRepository::archiveRoutine(const QString &id)
{
    auto query = sql(m_db, QStringLiteral("UPDATE routines SET archived=1 WHERE id=? AND user_id=1 AND archived=0"), {id});
    if (query.numRowsAffected() != 1) {
        throw std::runtime_error("La rutina ya no está disponible.");
    }
}

} // namespace gymtrack::persistence
