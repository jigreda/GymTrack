#include "ProgressStatistics.h"

namespace gymtrack::services {

QVector<core::Workout> filterWorkouts(const QVector<core::Workout> &workouts, const ProgressFilter &filter)
{
    QVector<core::Workout> result;
    if (filter.from.isValid() && filter.to.isValid() && filter.from > filter.to) return result;
    for (auto workout : workouts) {
        if ((filter.from.isValid() && workout.date < filter.from)
            || (filter.to.isValid() && workout.date > filter.to)) continue;
        if (!filter.routineId.isEmpty() && workout.routineId != filter.routineId) continue;
        if (!filter.exerciseId.isEmpty()) {
            QVector<core::WorkoutExercise> matching;
            for (const auto &exercise : workout.exercises) {
                if (exercise.exerciseId == filter.exerciseId) matching.append(exercise);
            }
            workout.exercises = matching;
        }
        if (!workout.exercises.isEmpty()) result.append(workout);
    }
    return result;
}

ProgressSummary summarize(const QVector<core::Workout> &workouts)
{
    ProgressSummary result;
    QMap<QString, int> routineCounts;
    QMap<QString, QString> routineNames;
    for (const auto &workout : workouts) {
        ++result.workoutCount;
        ++result.sessionsPerDay[workout.date];
        ++routineCounts[workout.routineId];
        if (!routineNames.contains(workout.routineId)) routineNames[workout.routineId] = workout.routineName;
        for (const auto &exercise : workout.exercises) {
            for (const auto &set : exercise.sets) {
                const qint64 volume = set.weightGrams * set.reps;
                result.volumeGramReps += volume;
                result.volumePerDay[workout.date] += volume;
                result.maximumWeightGrams = qMax(result.maximumWeightGrams, set.weightGrams);
                auto &dailyMax = result.weightPerExercise[exercise.exerciseId][workout.date];
                dailyMax = qMax(dailyMax, set.weightGrams);
                auto &record = result.records[exercise.exerciseId];
                if (record.exerciseId.isEmpty() || set.weightGrams > record.weightGrams
                    || (set.weightGrams == record.weightGrams && workout.date < record.date)) {
                    record = {exercise.exerciseId, exercise.exerciseName,
                              set.weightGrams, workout.date, set.reps};
                }
            }
        }
    }
    int highest = 0;
    for (auto it = routineCounts.cbegin(); it != routineCounts.cend(); ++it) {
        if (it.value() > highest) {
            highest = it.value();
            result.mostUsedRoutine = routineNames.value(it.key());
        }
    }
    return result;
}

namespace {

QString trimDecimals(double value)
{
    QString text = QString::number(value, 'f', 3);
    while (text.endsWith(QLatin1Char('0'))) text.chop(1);
    if (text.endsWith(QLatin1Char('.'))) text.chop(1);
    return text == QStringLiteral("-0") ? QStringLiteral("0") : text;
}

} // namespace

QString formatKg(qint64 weightGrams)
{
    return trimDecimals(weightGrams / 1000.0);
}

QString formatVolume(qint64 gramReps)
{
    return trimDecimals(gramReps / 1000.0);
}

qint64 workoutVolumeGramReps(const core::Workout &workout)
{
    qint64 total = 0;
    for (const auto &exercise : workout.exercises) {
        for (const auto &set : exercise.sets) {
            total += set.weightGrams * set.reps;
        }
    }
    return total;
}

qint64 maximumWeightForExercise(const core::Workout &workout, const QString &exerciseId)
{
    qint64 maximum = 0;
    for (const auto &exercise : workout.exercises) {
        if (exercise.exerciseId != exerciseId) continue;
        for (const auto &set : exercise.sets) {
            maximum = qMax(maximum, set.weightGrams);
        }
    }
    return maximum;
}

PreviousSession previousSessionForExercise(const QVector<core::Workout> &workouts,
                                           const QString &exerciseId,
                                           const QDate &referenceDate,
                                           const QString &excludedWorkoutId)
{
    PreviousSession result;
    if (exerciseId.isEmpty()) return result;

    for (const auto &workout : workouts) {
        if (workout.id == excludedWorkoutId) continue;
        if (referenceDate.isValid() && workout.date > referenceDate) continue;
        if (maximumWeightForExercise(workout, exerciseId) == 0
            && !workout.exercises.isEmpty()) {
            // Puede ser una serie sin peso (ej. dominadas): sigue siendo historial válido.
            bool present = false;
            for (const auto &exercise : workout.exercises) {
                present |= exercise.exerciseId == exerciseId;
            }
            if (!present) continue;
        }
        if (!result.found || workout.date > result.workout.date) {
            result = {true, workout};
        }
    }
    return result;
}

} // namespace gymtrack::services
