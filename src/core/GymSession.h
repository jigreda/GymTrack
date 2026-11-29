#pragma once

#include "RoutineModels.h"
#include "WorkoutModels.h"

#include <QObject>
#include <memory>

namespace gymtrack::persistence {
class Database;
class CatalogRepository;
class WorkoutRepository;
}

namespace gymtrack {
namespace core {

/*
 * Fachada compartida. Confirma SQLite antes de actualizar las vistas.
 * El constructor sin ruta usa una base aislada en memoria (pruebas/previsualización).
 */
class GymSession : public QObject
{
    Q_OBJECT

public:
    explicit GymSession(QObject *parent = nullptr);
    explicit GymSession(const QString &databasePath, QObject *parent = nullptr);
    ~GymSession() override;

    QString userName() const { return m_userName; }
    bool updateUserName(const QString &name);
    const QVector<Exercise> &exercises() const { return m_exercises; }
    const Exercise *findExercise(const QString &id) const;
    QVector<Exercise> filterExercises(TrainingCategory category = TrainingCategory::All,
                                     const QString &search = {},
                                     MuscleGroup group = MuscleGroup::All,
                                     bool includeArchived = false) const;
    int archivedExerciseCount() const;
    ExerciseUsage exerciseUsage(const QString &id) const;
    bool upsertExercise(const Exercise &exercise);
    bool archiveExercise(const QString &id);
    bool restoreExercise(const QString &id);
    bool importRoutineTemplates();
    bool backupDatabase(const QString &destinationPath);
    QString lastError() const { return m_error; }
    const QVector<Workout> &workouts() const { return m_workouts; }
    const Workout *findWorkout(const QString &id) const;
    bool upsertWorkout(const Workout &workout);
    bool removeWorkout(const QString &id);

    const QVector<Routine> &routines() const { return m_routines; }
    int routineCount() const { return m_routines.size(); }

    const Routine *findRoutine(const QString &id) const;
    int indexOfRoutine(const QString &id) const;

    bool upsertRoutine(const Routine &routine);
    bool removeRoutine(const QString &id);

    QStringList routineNames() const;
    QStringList exerciseNamesForRoutine(const QString &id) const;

signals:
    void userProfileChanged(const QString &userName);
    void routinesChanged();
    void exercisesChanged();
    void operationFailed(const QString &message);
    void workoutsChanged();

private:
    QString m_userName;
    QVector<Routine> m_routines;
    QVector<Exercise> m_exercises;
    QString m_error;
    std::unique_ptr<persistence::Database> m_database;
    std::unique_ptr<persistence::CatalogRepository> m_catalog;
    std::unique_ptr<persistence::WorkoutRepository> m_workoutRepository;
    QVector<Workout> m_workouts;
    bool fail(const std::exception &error);
};

} // namespace core
} // namespace gymtrack
