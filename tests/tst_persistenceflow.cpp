#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>

#include "components/StatCard.h"
#include "core/GymSession.h"
#include "dashboard/DashboardWidget.h"
#include "progreso/ProgresoWidget.h"
#include "progreso/WorkoutDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

class PersistenceFlowTest : public QObject
{
    Q_OBJECT
private slots:
    void separateProcessRestart()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("restart.sqlite"));
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--write-fixture"), path});
        QVERIFY(child.waitForStarted());
        QVERIFY(child.waitForFinished(30000));
        QCOMPARE(child.exitStatus(), QProcess::NormalExit);
        QVERIFY2(child.exitCode() == 0, child.readAllStandardError().constData());

        GymSession session(path);
        QCOMPARE(session.routineCount(), 1);
        QCOMPARE(session.workouts().size(), 1);
        ProgresoWidget progress(&session);
        DashboardWidget dashboard(&session, nullptr);
        auto *table = progress.findChild<QTableWidget *>(QStringLiteral("progressHistory"));
        auto *count = dashboard.findChild<StatCard *>(QStringLiteral("dashboardWorkoutCount"));
        QVERIFY(table && count);
        QCOMPARE(table->rowCount(), 1); // una sesión = una fila agrupada
        QCOMPARE(count->value(), QStringLiteral("1"));
        auto workout = session.workouts().first();
        auto routine = *session.findRoutine(workout.routineId);
        routine.name = QStringLiteral("Renombrada");
        routine.exercises.clear();
        QVERIFY(session.upsertRoutine(routine));
        QCOMPARE(session.workouts().first().routineName, QStringLiteral("Push"));
        QCOMPARE(table->rowCount(), 1); // una sesión = una fila agrupada
        QVERIFY(session.removeRoutine(routine.id));
        WorkoutDialog edit(&session, nullptr, &workout);
        auto *sets = edit.findChild<QTableWidget *>(QStringLiteral("workoutSets"));
        QVERIFY(sets);
        QCOMPARE(sets->rowCount(), 3);
        qobject_cast<QSpinBox *>(sets->cellWidget(0, 2))->setValue(7);
        edit.findChild<QPushButton *>(QStringLiteral("saveWorkout"))->click();
        QCOMPARE(edit.result(), int(QDialog::Accepted));
        QCOMPARE(session.workouts().first().exercises.first().sets.first().reps, 7);
        QVERIFY(session.removeWorkout(workout.id));
        QCOMPARE(table->rowCount(), 0);
    }
    void cancellationDoesNotPersist()
    {
        GymSession session;
        WorkoutDialog dialog(&session);
        dialog.findChild<QPushButton *>(QStringLiteral("addWorkoutSet"))->click();
        dialog.reject();
        QVERIFY(session.workouts().isEmpty());
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (app.arguments().size() == 3 && app.arguments()[1] == QStringLiteral("--write-fixture")) {
        try {
            GymSession session(app.arguments()[2]);
            const auto routine = RoutineCatalog::demoRoutines().first();
            if (!session.upsertRoutine(routine)) return 1;
            Workout workout{QStringLiteral("restart"), QDate::currentDate(), routine.id, {}, {},
                {{QStringLiteral("1"), {}, {{1, 10, 60000}, {2, 8, 62500}}},
                 {QStringLiteral("push-02"), {}, {{1, 10, 40000}}}}};
            if (!session.upsertWorkout(workout)) return 2;
            return 0;
        } catch (const std::exception &error) {
            qCritical("%s", error.what());
            return 3;
        }
    }
    PersistenceFlowTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_persistenceflow.moc"
