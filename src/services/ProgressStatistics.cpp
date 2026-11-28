#include "ProgressStatistics.h"

namespace gymtrack::services {

QVector<core::Workout> filterWorkouts(const QVector<core::Workout> &workouts, const ProgressFilter &filter)
{
    QVector<core::Workout> result;
    if (filter.from.isValid() && filter.to.isValid() && filter.from > filter.to) return result;
    for (auto workout : workouts) {
        if ((filter.from.isValid() && workout.date < filter.from)
            || (filter.to.isValid() && workout.date > filter.to)) continue;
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
                    record = {exercise.exerciseId, exercise.exerciseName, set.weightGrams, workout.date};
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

} // namespace gymtrack::services
