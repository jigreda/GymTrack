#include "GymSession.h"
#include "persistence/Database.h"
#include "persistence/CatalogRepository.h"
#include "persistence/WorkoutRepository.h"
#include <algorithm>

namespace gymtrack::core {

GymSession::GymSession(QObject *parent)
    : GymSession(QStringLiteral(":memory:"), parent)
{
}

GymSession::GymSession(const QString &path, QObject *parent)
    : QObject(parent)
    , m_database(std::make_unique<persistence::Database>(path))
    , m_catalog(std::make_unique<persistence::CatalogRepository>(m_database->connection()))
    , m_workoutRepository(std::make_unique<persistence::WorkoutRepository>(m_database->connection()))
{
    m_catalog->seedExercises();
    m_userName = m_catalog->localUserName();
    m_exercises = m_catalog->exercises();
    m_routines = m_catalog->routines();
    m_workouts = m_workoutRepository->all();
}

GymSession::~GymSession() = default;

bool GymSession::updateUserName(const QString &name)
{
    try {
        m_catalog->updateLocalUserName(name);
        m_userName = m_catalog->localUserName();
        m_error.clear();
        emit userProfileChanged(m_userName);
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

const Workout *GymSession::findWorkout(const QString &id) const
{
    for (const auto &workout : m_workouts) {
        if (workout.id == id) return &workout;
    }
    return nullptr;
}

bool GymSession::upsertWorkout(const Workout &workout)
{
    const auto copy = workout;
    try {
        m_workoutRepository->save(copy);
        m_workouts = m_workoutRepository->all();
        m_error.clear();
        emit workoutsChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::removeWorkout(const QString &id)
{
    try {
        m_workoutRepository->remove(id);
        m_workouts = m_workoutRepository->all();
        m_error.clear();
        emit workoutsChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::fail(const std::exception &error)
{
    m_error = QString::fromUtf8(error.what());
    emit operationFailed(m_error);
    return false;
}

const Exercise *GymSession::findExercise(const QString &id) const
{
    for (const auto &exercise : m_exercises) {
        if (exercise.id == id) return &exercise;
    }
    return nullptr;
}

QVector<Exercise> GymSession::filterExercises(TrainingCategory category, const QString &search,
                                             MuscleGroup group, bool includeArchived) const
{
    return ExerciseCatalog::filter(category, search, group, m_exercises, includeArchived);
}

int GymSession::archivedExerciseCount() const
{
    int count = 0;
    for (const auto &exercise : m_exercises) {
        if (exercise.archived) {
            ++count;
        }
    }
    return count;
}

ExerciseUsage GymSession::exerciseUsage(const QString &id) const
{
    ExerciseUsage usage;
    for (const auto &routine : m_routines) {
        for (const auto &item : routine.exercises) {
            if (item.exerciseId == id) {
                ++usage.routineCount;
                break;
            }
        }
    }
    for (const auto &workout : m_workouts) {
        for (const auto &item : workout.exercises) {
            if (item.exerciseId == id) {
                ++usage.workoutCount;
                break;
            }
        }
    }
    return usage;
}

bool GymSession::upsertExercise(const Exercise &exercise)
{
    try {
        m_catalog->saveExercise(exercise);
        m_exercises = m_catalog->exercises();
        m_error.clear();
        emit exercisesChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::archiveExercise(const QString &id)
{
    try {
        m_catalog->archiveExercise(id);
        m_exercises = m_catalog->exercises();
        m_error.clear();
        emit exercisesChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::restoreExercise(const QString &id)
{
    try {
        m_catalog->restoreExercise(id);
        m_exercises = m_catalog->exercises();
        m_error.clear();
        emit exercisesChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

const Routine *GymSession::findRoutine(const QString &id) const
{
    const int index = indexOfRoutine(id);
    return index < 0 ? nullptr : &m_routines.at(index);
}

int GymSession::indexOfRoutine(const QString &id) const
{
    for (int i = 0; i < m_routines.size(); ++i) {
        if (m_routines.at(i).id == id) return i;
    }
    return -1;
}

bool GymSession::upsertRoutine(const Routine &routine)
{
    // La copia evita invalidar referencias de llamadores antiguos al recargar.
    const Routine copy = routine;
    try {
        m_catalog->saveRoutine(copy);
        m_routines = m_catalog->routines();
        m_error.clear();
        emit routinesChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::removeRoutine(const QString &id)
{
    try {
        m_catalog->archiveRoutine(id);
        m_routines = m_catalog->routines();
        m_error.clear();
        emit routinesChanged();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

bool GymSession::importRoutineTemplates()
{
    for (auto routine : RoutineCatalog::demoRoutines()) {
        // Nuevos IDs: no resucitar ni sobrescribir rutinas del usuario.
        routine.id = RoutineBuilder::createEmpty({}, {}, routine.category).id;
        routine.exercises.erase(std::remove_if(routine.exercises.begin(), routine.exercises.end(),
            [this](const RoutineExercise &item) {
                const auto *exercise = findExercise(item.exerciseId);
                return !exercise || exercise->archived;
            }), routine.exercises.end());
        if (!upsertRoutine(routine)) return false;
    }
    return true;
}

bool GymSession::backupDatabase(const QString &destinationPath)
{
    try {
        m_database->backupTo(destinationPath);
        m_error.clear();
        return true;
    } catch (const std::exception &error) { return fail(error); }
}

QStringList GymSession::routineNames() const
{
    QStringList names;
    for (const auto &routine : m_routines) names.append(routine.name);
    return names;
}

QStringList GymSession::exerciseNamesForRoutine(const QString &id) const
{
    QStringList names;
    const auto *routine = findRoutine(id);
    if (routine) {
        for (const auto &item : routine->exercises) {
            const auto *exercise = findExercise(item.exerciseId);
            if (exercise) names.append(exercise->name);
        }
    }
    return names;
}

} // namespace gymtrack::core
