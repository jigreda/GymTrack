#include "RoutineModels.h"

#include <QUuid>
#include <QtGlobal>

namespace gymtrack {
namespace core {
namespace {

int clampInt(int value, int minimum, int maximum)
{
    return qBound(minimum, value, maximum);
}

double clampWeight(double value)
{
    return qBound(0.0, value, 500.0);
}

bool categoryAccepts(const Routine &routine, const Exercise &exercise)
{
    if (routine.category == TrainingCategory::All
        || routine.category == TrainingCategory::FullBody) {
        return true;
    }
    return exercise.category == routine.category;
}

int indexOfExercise(const Routine &routine, const QString &exerciseId)
{
    for (int i = 0; i < routine.exercises.size(); ++i) {
        if (routine.exercises.at(i).exerciseId == exerciseId) {
            return i;
        }
    }
    return -1;
}

} // namespace

namespace RoutineCatalog {

QVector<Routine> demoRoutines()
{
    return {
        {QStringLiteral("routine-push"),
         QStringLiteral("Push"),
         QStringLiteral("Empuje de tren superior: pecho, hombros y tríceps."),
         TrainingCategory::Push,
         {{QStringLiteral("1"), 3, 10, 60.0},
          {QStringLiteral("push-02"), 3, 10, 40.0},
          {QStringLiteral("push-04"), 3, 12, 20.0}}},
        {QStringLiteral("routine-pull"),
         QStringLiteral("Pull"),
         QStringLiteral("Tracción de tren superior: espalda, deltoides posterior y bíceps."),
         TrainingCategory::Pull,
         {{QStringLiteral("2"), 4, 8, 0.0},
          {QStringLiteral("pull-03"), 3, 10, 50.0},
          {QStringLiteral("5"), 3, 12, 18.0}}},
        {QStringLiteral("routine-legs"),
         QStringLiteral("Legs"),
         QStringLiteral("Entrenamiento de piernas y glúteos."),
         TrainingCategory::Legs,
         {{QStringLiteral("3"), 4, 10, 80.0},
          {QStringLiteral("legs-04"), 3, 6, 100.0},
          {QStringLiteral("legs-06"), 3, 15, 30.0}}},
        {QStringLiteral("routine-fullbody"),
         QStringLiteral("Full Body"),
         QStringLiteral("Rutina completa para entrenar todo el cuerpo."),
         TrainingCategory::FullBody,
         {{QStringLiteral("1"), 3, 10, 55.0},
          {QStringLiteral("3"), 3, 12, 70.0},
          {QStringLiteral("pull-03"), 3, 10, 45.0}}},
    };
}

RoutinePresentation presentationFor(const Routine &routine)
{
    switch (routine.category) {
    case TrainingCategory::Push:
        return {QStringLiteral("dumbbell"), QStringLiteral("red"),
                QStringLiteral(":/images/routine-push.jpg")};
    case TrainingCategory::Pull:
        return {QStringLiteral("activity"), QStringLiteral("orange"),
                QStringLiteral(":/images/routine-pull.jpg")};
    case TrainingCategory::Legs:
        return {QStringLiteral("bolt"), QStringLiteral("red"),
                QStringLiteral(":/images/routine-legs.jpg")};
    case TrainingCategory::FullBody:
    case TrainingCategory::All:
    default:
        return {QStringLiteral("layers"), QStringLiteral("orange"),
                QStringLiteral(":/images/hero-gym.jpg")};
    }
}

} // namespace RoutineCatalog

Routine RoutineBuilder::createEmpty(const QString &name,
                                    const QString &description,
                                    TrainingCategory category)
{
    Routine routine;
    routine.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    routine.name = name.trimmed();
    routine.description = description.trimmed();
    routine.category = category;
    routine.exercises.clear();
    return routine;
}

bool RoutineBuilder::canAdd(const Routine &routine, const QString &exerciseId,
                           const QVector<Exercise> &catalog)
{
    const Exercise *exercise = ExerciseCatalog::findById(exerciseId, catalog);
    if (!exercise || exercise->archived || !categoryAccepts(routine, *exercise)) {
        return false;
    }
    return indexOfExercise(routine, exerciseId) < 0;
}

bool RoutineBuilder::addExercise(Routine &routine,
                                 const QString &exerciseId,
                                 int sets,
                                 int reps,
                                 double weightKg, const QVector<Exercise> &catalog)
{
    if (!canAdd(routine, exerciseId, catalog)) {
        return false;
    }

    RoutineExercise item;
    item.exerciseId = exerciseId;
    item.sets = clampInt(sets, 1, 10);
    item.reps = clampInt(reps, 1, 50);
    item.weightKg = clampWeight(weightKg);
    routine.exercises.append(item);
    return true;
}

bool RoutineBuilder::removeExercise(Routine &routine, const QString &exerciseId)
{
    const int index = indexOfExercise(routine, exerciseId);
    if (index < 0) {
        return false;
    }
    routine.exercises.removeAt(index);
    return true;
}

bool RoutineBuilder::updateExercise(Routine &routine,
                                    const QString &exerciseId,
                                    int sets,
                                    int reps,
                                    double weightKg)
{
    const int index = indexOfExercise(routine, exerciseId);
    if (index < 0) {
        return false;
    }

    RoutineExercise &item = routine.exercises[index];
    item.sets = clampInt(sets, 1, 10);
    item.reps = clampInt(reps, 1, 50);
    item.weightKg = clampWeight(weightKg);
    return true;
}

QVector<Exercise> RoutineBuilder::availableExercises(const Routine &routine,
                                                     const QString &nameSearch,
                                                     const QVector<Exercise> &catalog)
{
    QVector<Exercise> result;
    const QString needle = nameSearch.trimmed();
    for (const Exercise &exercise : catalog) {
        if (exercise.archived || !categoryAccepts(routine, exercise)) {
            continue;
        }
        if (indexOfExercise(routine, exercise.id) >= 0) {
            continue;
        }
        if (!needle.isEmpty()
            && !exercise.name.contains(needle, Qt::CaseInsensitive)) {
            continue;
        }
        result.append(exercise);
    }
    return result;
}

QString RoutineBuilder::validationError(const Routine &routine)
{
    if (routine.name.trimmed().isEmpty()) {
        return QStringLiteral("Escribe un nombre para la rutina.");
    }
    if (routine.category != TrainingCategory::Push
        && routine.category != TrainingCategory::Pull
        && routine.category != TrainingCategory::Legs
        && routine.category != TrainingCategory::FullBody) {
        return QStringLiteral("Selecciona una categoría Push, Pull, Legs o Full Body.");
    }
    return {};
}

} // namespace core
} // namespace gymtrack
