#pragma once

#include "ExerciseCatalog.h"
#include "TrainingTypes.h"

#include <QVector>

namespace gymtrack {
namespace core {

/* Configuración de un ejercicio dentro de una rutina (nunca del catálogo). */
struct RoutineExercise {
    QString exerciseId;
    int sets = 3;
    int reps = 10;
    double weightKg = 0.0;

    bool operator==(const RoutineExercise &other) const
    {
        return exerciseId == other.exerciseId
            && sets == other.sets
            && reps == other.reps
            && qFuzzyCompare(weightKg + 1.0, other.weightKg + 1.0);
    }
};

struct Routine {
    QString id;
    QString name;
    QString description;
    TrainingCategory category = TrainingCategory::All;
    QVector<RoutineExercise> exercises;
};

struct RoutinePresentation {
    QString iconKey;
    QString accent;
    QString imagePath;
};

namespace RoutineCatalog {
/* Rutinas demostrativas existentes, conservadas y enlazadas al catálogo. */
QVector<Routine> demoRoutines();
RoutinePresentation presentationFor(const Routine &routine);
} // namespace RoutineCatalog

namespace RoutineBuilder {
/* Una rutina nueva empieza vacía: la categoría NO agrega ejercicios. */
Routine createEmpty(const QString &name,
                    const QString &description,
                    TrainingCategory category);

bool canAdd(const Routine &routine, const QString &exerciseId,
            const QVector<Exercise> &catalog = ExerciseCatalog::all());
bool addExercise(Routine &routine,
                 const QString &exerciseId,
                 int sets,
                 int reps,
                 double weightKg, const QVector<Exercise> &catalog = ExerciseCatalog::all());
bool removeExercise(Routine &routine, const QString &exerciseId);
bool updateExercise(Routine &routine,
                    const QString &exerciseId,
                    int sets,
                    int reps,
                    double weightKg);

/* Opciones disponibles para la categoría, sin los ejercicios ya elegidos. */
QVector<Exercise> availableExercises(const Routine &routine,
                                     const QString &nameSearch = QString(),
                                     const QVector<Exercise> &catalog = ExerciseCatalog::all());

QString validationError(const Routine &routine);
} // namespace RoutineBuilder

} // namespace core
} // namespace gymtrack
