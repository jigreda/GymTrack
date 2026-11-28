#pragma once

#include <QDate>
#include <QString>
#include <QVector>

namespace gymtrack::core {

struct WorkoutSet {
    int number = 1;
    int reps = 10;
    qint64 weightGrams = 0;
};

struct WorkoutExercise {
    QString exerciseId;
    QString exerciseName; // Instantánea, no cambia al renombrar el catálogo.
    QVector<WorkoutSet> sets;
};

struct Workout {
    QString id;
    QDate date = QDate::currentDate();
    QString routineId; // Vacío para entrenamiento libre.
    QString routineName;
    QString notes;
    QVector<WorkoutExercise> exercises;
};

} // namespace gymtrack::core
