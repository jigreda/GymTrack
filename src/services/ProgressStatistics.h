#pragma once

#include "core/WorkoutModels.h"
#include <QMap>

namespace gymtrack::services {

struct ProgressFilter {
    QDate from;
    QDate to;
    QString exerciseId;
};

struct PersonalRecord {
    QString exerciseId;
    QString name;
    qint64 weightGrams = 0;
    QDate date;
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

} // namespace gymtrack::services
