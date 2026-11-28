#include <QtTest>
#include "services/ProgressStatistics.h"

using namespace gymtrack::core;
using namespace gymtrack::services;

class ProgressStatisticsTest : public QObject
{
    Q_OBJECT
private slots:
    void realMetricsAndInclusiveFilters()
    {
        const QDate first(2026, 11, 1), last(2026, 11, 2);
        const QVector<Workout> workouts{
            {QStringLiteral("a"), first, QStringLiteral("push"), QStringLiteral("Push"), {},
                {{QStringLiteral("bench"), QStringLiteral("Banca"), {{1,10,60000},{2,8,62500}}},
                 {QStringLiteral("fly"), QStringLiteral("Aperturas"), {{1,10,40000}}}}},
            {QStringLiteral("b"), last, QStringLiteral("push"), QStringLiteral("Push"), {},
                {{QStringLiteral("bench"), QStringLiteral("Banca"), {{1,5,65000}}}}},
            {QStringLiteral("c"), last, {}, QStringLiteral("Libre"), {},
                {{QStringLiteral("body"), QStringLiteral("Dominadas"), {{1,8,0}}}}}
        };
        const auto all = summarize(workouts);
        QCOMPARE(all.workoutCount, 3);
        QCOMPARE(all.volumeGramReps, qint64(1825000));
        QCOMPARE(all.maximumWeightGrams, qint64(65000));
        QCOMPARE(all.mostUsedRoutine, QStringLiteral("Push"));
        QCOMPARE(all.sessionsPerDay.value(last), 2);
        QCOMPARE(all.records.size(), 3);
        QCOMPARE(all.records.value(QStringLiteral("body")).weightGrams, qint64(0));
        QCOMPARE(all.records.value(QStringLiteral("bench")).date, last);
        QCOMPARE(all.weightPerExercise.value(QStringLiteral("bench")).value(first), qint64(62500));

        const auto bench = summarize(filterWorkouts(workouts, {first, last, QStringLiteral("bench")}));
        QCOMPARE(bench.workoutCount, 2);
        QCOMPARE(bench.volumeGramReps, qint64(1425000));
        const auto day = summarize(filterWorkouts(workouts, {last, last, {}}));
        QCOMPARE(day.workoutCount, 2);
        QCOMPARE(day.volumeGramReps, qint64(325000));
        QVERIFY(filterWorkouts(workouts, {last, first, {}}).isEmpty());
        QCOMPARE(summarize({}).workoutCount, 0);
        QVERIFY(summarize({}).records.isEmpty());
    }
};

QTEST_GUILESS_MAIN(ProgressStatisticsTest)
#include "tst_progressstatistics.moc"
