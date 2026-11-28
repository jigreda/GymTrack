#pragma once

#include "core/WorkoutModels.h"
#include <QMap>

namespace gymtrack::services {

struct ProgressFilter {
    QDate from;
    QDate to;
    QString exerciseId;
    QString routineId;
};

struct PersonalRecord {
    QString exerciseId;
    QString name;
    qint64 weightGrams = 0;
    QDate date;
    int reps = 0;
};

struct PreviousSession {
    bool found = false;
    core::Workout workout;
};

struct ProgressSummary {
    int workoutCount = 0;
    qint64 volumeGramReps = 0;
    qint64 maximumWeightGrams = 0;
    QString mostUsedRoutine;
    QMap<QDate, int> sessionsPerDay;
    QMap<QDate, qint64> volumePerDay;
    QMap<QString, PersonalRecord> records;
    QMap<QString, QMap<QDate, qint64>> weightPerExercise;
};

QVector<core::Workout> filterWorkouts(const QVector<core::Workout> &workouts, const ProgressFilter &filter = {});
ProgressSummary summarize(const QVector<core::Workout> &workouts);

/* Presentación: conserva gramos internos y recorta ceros solo al mostrar. */
QString formatKg(qint64 weightGrams);
QString formatVolume(qint64 gramReps);

/* Métricas reutilizables por el formulario y el historial agrupado. */
qint64 workoutVolumeGramReps(const core::Workout &workout);
qint64 maximumWeightForExercise(const core::Workout &workout, const QString &exerciseId);
PreviousSession previousSessionForExercise(const QVector<core::Workout> &workouts,
                                           const QString &exerciseId,
                                           const QDate &referenceDate = {},
                                           const QString &excludedWorkoutId = {});

} // namespace gymtrack::services
