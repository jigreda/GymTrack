#include <QtTest>
#include <QComboBox>
#include <QDialog>
#include <QListWidget>
#include <QVector>

#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"
#include "core/RoutineModels.h"
#include "rutinas/RoutineDialogs.h"
#include "progreso/WorkoutDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

class RoutineSelectionTest : public QObject
{
    Q_OBJECT

private slots:
    void newRoutineStartsEmpty();
    void addsOnlySelectedExercises();
    void removeDoesNotModifyCatalog();
    void parametersArePreserved();
    void editingPreservesExistingExercises();
    void workoutUsesOnlyRoutineExercises();
    void sessionKeepsManualSelection();
    void editingPreservesGramPrecision()
    {
        auto original = RoutineCatalog::demoRoutines().first();
        original.exercises[0].weightKg = 12.125;
        RoutineDialog dialog(original);
        QVERIFY(QMetaObject::invokeMethod(&dialog, "saveRoutine", Qt::DirectConnection));
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.routine().exercises.first().weightKg, 12.125);
    }
};

void RoutineSelectionTest::newRoutineStartsEmpty()
{
    const Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Push A"), QStringLiteral("Rutina de prueba"), TrainingCategory::Push);

    QCOMPARE(routine.name, QStringLiteral("Push A"));
    QCOMPARE(routine.category, TrainingCategory::Push);
    QVERIFY2(routine.exercises.isEmpty(), "La categoría no debe agregar ejercicios automáticamente");
}

void RoutineSelectionTest::addsOnlySelectedExercises()
{
    Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Push A"), QString(), TrainingCategory::Push);

    QVERIFY(RoutineBuilder::addExercise(routine, QStringLiteral("1"), 3, 10, 60.0));
    QVERIFY(RoutineBuilder::addExercise(routine, QStringLiteral("push-06"), 3, 12, 10.0));

    QCOMPARE(routine.exercises.size(), 2);
    QCOMPARE(routine.exercises.at(0).exerciseId, QStringLiteral("1"));
    QCOMPARE(routine.exercises.at(1).exerciseId, QStringLiteral("push-06"));

    QVERIFY(!routine.exercises.isEmpty());
    QVERIFY(RoutineBuilder::availableExercises(routine).size()
            == ExerciseCatalog::byCategory(TrainingCategory::Push).size() - 2);
}

void RoutineSelectionTest::removeDoesNotModifyCatalog()
{
    const int catalogSize = ExerciseCatalog::all().size();
    Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Push B"), QString(), TrainingCategory::Push);
    RoutineBuilder::addExercise(routine, QStringLiteral("1"), 3, 10, 60.0);

    QVERIFY(RoutineBuilder::removeExercise(routine, QStringLiteral("1")));
    QVERIFY(routine.exercises.isEmpty());
    QCOMPARE(ExerciseCatalog::all().size(), catalogSize);
    QVERIFY(ExerciseCatalog::contains(QStringLiteral("1")));
}

void RoutineSelectionTest::parametersArePreserved()
{
    Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Push C"), QString(), TrainingCategory::Push);
    RoutineBuilder::addExercise(routine, QStringLiteral("1"), 3, 10, 60.0);
    RoutineBuilder::addExercise(routine, QStringLiteral("push-06"), 3, 12, 10.0);

    QVERIFY(RoutineBuilder::updateExercise(routine, QStringLiteral("1"), 4, 8, 62.5));
    QCOMPARE(routine.exercises.at(0).sets, 4);
    QCOMPARE(routine.exercises.at(0).reps, 8);
    QCOMPARE(routine.exercises.at(0).weightKg, 62.5);

    QCOMPARE(routine.exercises.at(1).sets, 3);
    QCOMPARE(routine.exercises.at(1).reps, 12);
    QCOMPARE(routine.exercises.at(1).weightKg, 10.0);
}

void RoutineSelectionTest::editingPreservesExistingExercises()
{
    const Routine original = RoutineCatalog::demoRoutines().first();
    RoutineDialog dialog(original);

    const QListWidget *selectedList =
            dialog.findChild<QListWidget *>(QStringLiteral("selectedList"));
    QVERIFY(selectedList);
    QCOMPARE(selectedList->count(), original.exercises.size());

    dialog.accept();
    QCOMPARE(dialog.routine().id, original.id);
    QCOMPARE(dialog.routine().exercises.size(), original.exercises.size());
    for (int i = 0; i < original.exercises.size(); ++i) {
        QCOMPARE(dialog.routine().exercises.at(i), original.exercises.at(i));
    }
}

void RoutineSelectionTest::workoutUsesOnlyRoutineExercises()
{
    GymSession session;
    QVERIFY(session.upsertRoutine(RoutineCatalog::demoRoutines().first()));
    const Routine *push = session.findRoutine(QStringLiteral("routine-push"));
    QVERIFY(push);

    WorkoutDialog dialog(&session);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    QCOMPARE(combos.size(), 2);
    QComboBox *routineCombo = combos.at(0);
    QComboBox *exerciseCombo = combos.at(1);

    const int pushIndex = routineCombo->findData(QStringLiteral("routine-push"));
    QVERIFY(pushIndex >= 0);
    routineCombo->setCurrentIndex(pushIndex);

    QVector<QString> offeredIds;
    for (int i = 0; i < exerciseCombo->count(); ++i) {
        offeredIds.append(exerciseCombo->itemData(i).toString());
    }
    QCOMPARE(offeredIds.size(), push->exercises.size());
    QVERIFY(!offeredIds.contains(QStringLiteral("push-03")));
    QCOMPARE(dialog.selectedRoutineId(), QStringLiteral("routine-push"));
    QVERIFY(offeredIds.contains(dialog.selectedExerciseId()));
}

void RoutineSelectionTest::sessionKeepsManualSelection()
{
    GymSession session;
    Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Legs A"), QString(), TrainingCategory::Legs);
    RoutineBuilder::addExercise(routine, QStringLiteral("3"), 4, 10, 80.0);

    QVERIFY(session.upsertRoutine(routine));
    const Routine *stored = session.findRoutine(routine.id);
    QVERIFY(stored);
    QCOMPARE(stored->exercises.size(), 1);
    QCOMPARE(session.exerciseNamesForRoutine(routine.id).first(),
             QStringLiteral("Sentadilla"));

    QVERIFY(session.removeRoutine(routine.id));
    QVERIFY(!session.findRoutine(routine.id));
    QVERIFY(ExerciseCatalog::contains(QStringLiteral("3")));
}

QTEST_MAIN(RoutineSelectionTest)
#include "tst_routineselection.moc"
