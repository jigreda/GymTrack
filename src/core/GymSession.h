#pragma once

#include "RoutineModels.h"

#include <QObject>
#include <memory>

namespace gymtrack::persistence {
class Database;
class CatalogRepository;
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

    const QVector<Exercise> &exercises() const { return m_exercises; }
    const Exercise *findExercise(const QString &id) const;
    QVector<Exercise> filterExercises(TrainingCategory category = TrainingCategory::All,
                                     const QString &search = {},
                                     MuscleGroup group = MuscleGroup::All) const;
    bool upsertExercise(const Exercise &exercise);
    bool archiveExercise(const QString &id);
    bool importRoutineTemplates();
    QString lastError() const { return m_error; }

    const QVector<Routine> &routines() const { return m_routines; }
    int routineCount() const { return m_routines.size(); }

    Routine *findRoutine(const QString &id);
    const Routine *findRoutine(const QString &id) const;
    int indexOfRoutine(const QString &id) const;

    bool upsertRoutine(const Routine &routine);
    bool removeRoutine(const QString &id);

    QStringList routineNames() const;
    QStringList exerciseNamesForRoutine(const QString &id) const;

signals:
    void routinesChanged();
    void exercisesChanged();
    void operationFailed(const QString &message);

private:
    QVector<Routine> m_routines;
    QVector<Exercise> m_exercises;
    QString m_error;
    std::unique_ptr<persistence::Database> m_database;
    std::unique_ptr<persistence::CatalogRepository> m_catalog;
    bool fail(const std::exception &error);
};

} // namespace core
} // namespace gymtrack
