#include <QtTest>
#include <QFile>
#include <QTemporaryDir>
#include "services/ProgressExporter.h"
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

    void csvExporterEscapesAndWritesUtf8File()
    {
        QCOMPARE(ProgressExporter::escapeCsvField(QStringLiteral("Simple")), QStringLiteral("Simple"));
        QCOMPARE(ProgressExporter::escapeCsvField(QStringLiteral("Con, coma")), QStringLiteral("\"Con, coma\""));
        QCOMPARE(ProgressExporter::escapeCsvField(QStringLiteral("Con \"comillas\"")),
                 QStringLiteral("\"Con \"\"comillas\"\"\""));

        const QVector<Workout> workouts{
            {QStringLiteral("w1"), QDate(2026, 11, 20), {}, QString(), QStringLiteral("Buen ritmo, \"fuerte\""),
                {{QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 10, 60000}, {2, 8, 62500}}}}}
        };

        const QString csv = ProgressExporter::toCsv(workouts);
        const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), 3);
        QVERIFY(lines[0].startsWith(QStringLiteral("Fecha,Rutina,Ejercicio,Serie")));
        QVERIFY(lines[1].contains(QStringLiteral("2026-11-20,Entrenamiento libre,Press de banca,1,10,60,600")));
        QVERIFY(lines[1].contains(QStringLiteral("\"Buen ritmo, \"\"fuerte\"\"\"")));
        QVERIFY(lines[2].contains(QStringLiteral("Press de banca,2,8,62.5,500")));

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString outPath = dir.filePath(QStringLiteral("progreso.csv"));
        QString error;
        QVERIFY(!ProgressExporter::exportToCsvFile(outPath, {}, &error));
        QVERIFY(!error.isEmpty());

        error.clear();
        QVERIFY2(ProgressExporter::exportToCsvFile(outPath, workouts, &error), qPrintable(error));
        QFile written(outPath);
        QVERIFY(written.open(QIODevice::ReadOnly));
        const QByteArray bytes = written.readAll();
        QVERIFY(bytes.startsWith(QByteArray("\xEF\xBB\xBF", 3)));
        QCOMPARE(QString::fromUtf8(bytes.mid(3)), csv);
    }
};

QTEST_GUILESS_MAIN(ProgressStatisticsTest)
#include "tst_progressstatistics.moc"
