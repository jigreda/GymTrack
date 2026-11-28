#include <QtTest>

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTemporaryDir>

#include "components/RoutineCard.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"
#include "core/RoutineModels.h"
#include "core/WorkoutModels.h"
#include "progreso/ProgresoWidget.h"
#include "progreso/WorkoutDialog.h"
#include "rutinas/RutinasWidget.h"
#include "services/ProgressStatistics.h"

using namespace gymtrack;
using namespace gymtrack::core;
using namespace gymtrack::services;

namespace {

QPushButton *findButton(QObject *root, const QString &text)
{
    if (!root) return nullptr;
    const auto buttons = root->findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == text) return button;
    }
    return nullptr;
}

QLabel *findLabelWithText(QObject *root, const QString &needle)
{
    if (!root) return nullptr;
    const auto labels = root->findChildren<QLabel *>();
    for (QLabel *label : labels) {
        if (label->text().contains(needle)) return label;
    }
    return nullptr;
}

Workout makeWorkout(const QString &id, const QDate &date, const QString &routineId,
                    const QString &routineName, const QVector<WorkoutExercise> &exercises)
{
    Workout workout;
    workout.id = id;
    workout.date = date;
    workout.routineId = routineId;
    workout.routineName = routineName;
    workout.exercises = exercises;
    return workout;
}

void seedDemoRoutines(GymSession &session)
{
    for (const auto &routine : RoutineCatalog::demoRoutines()) {
        QVERIFY(session.upsertRoutine(routine));
    }
}

} // namespace

class PowerPulseTest : public QObject
{
    Q_OBJECT

private slots:
    void duplicateRoutineCreatesIndependentCopy();
    void reorderKeepsParametersAndBoundaries();
    void routineSummaryDetectsMixedTraining();
    void formattingKeepsInternalPrecision();
    void previousSessionUsesRealDataAndCanExcludeEditedWorkout();
    void filtersCombineDateRoutineAndExercise();
    void workoutDialogPrefillsTargetsAndShowsHistory();
    void workoutDialogComparesDraftAgainstPreviousSession();
    void historyIsGroupedAndExpandable();
    void quickFiltersAndClearKeepViewsConsistent();
    void routinesDuplicateReorderAndPersist();
    void captureScreenshotsWhenRequested();
};

void PowerPulseTest::duplicateRoutineCreatesIndependentCopy()
{
    const Routine original = RoutineCatalog::demoRoutines().first();
    const Routine copy = RoutineBuilder::duplicateRoutine(
        original, {original.name, original.name + QStringLiteral(" (copia)")});

    QVERIFY(copy.id != original.id);
    QCOMPARE(copy.name, original.name + QStringLiteral(" (copia 2)"));
    QCOMPARE(copy.description, original.description);
    QCOMPARE(copy.category, original.category);
    QCOMPARE(copy.exercises.size(), original.exercises.size());
    for (int i = 0; i < original.exercises.size(); ++i) {
        QCOMPARE(copy.exercises.at(i), original.exercises.at(i));
    }

    Routine mutableCopy = copy;
    QVERIFY(RoutineBuilder::updateExercise(mutableCopy, QStringLiteral("1"), 5, 7, 12.125));
    QCOMPARE(original.exercises.first().sets, 3);
    QCOMPARE(original.exercises.first().reps, 10);
    QCOMPARE(copy.exercises.first().reps, 10);
    QCOMPARE(mutableCopy.exercises.first().reps, 7);
}

void PowerPulseTest::reorderKeepsParametersAndBoundaries()
{
    Routine routine = RoutineCatalog::demoRoutines().first();
    const auto original = routine.exercises;

    QVERIFY(RoutineBuilder::moveExercise(routine, QStringLiteral("push-02"), -1));
    QCOMPARE(routine.exercises.size(), original.size());
    QCOMPARE(routine.exercises.at(0).exerciseId, QStringLiteral("push-02"));
    QCOMPARE(routine.exercises.at(1).exerciseId, QStringLiteral("1"));
    QCOMPARE(routine.exercises.at(0).sets, original.at(1).sets);
    QCOMPARE(routine.exercises.at(0).reps, original.at(1).reps);
    QCOMPARE(routine.exercises.at(0).weightKg, original.at(1).weightKg);

    QVERIFY(!RoutineBuilder::moveExercise(routine, QStringLiteral("push-02"), -1));
    QVERIFY(RoutineBuilder::moveExercise(routine, QStringLiteral("push-02"), 1));
    QCOMPARE(routine.exercises.at(1).exerciseId, QStringLiteral("push-02"));

    const Routine single = RoutineBuilder::createEmpty(
        QStringLiteral("Una"), QString(), TrainingCategory::Push);
    QVERIFY(!RoutineBuilder::moveExercise(
        const_cast<Routine &>(single), QStringLiteral("1"), 1));
}

void PowerPulseTest::routineSummaryDetectsMixedTraining()
{
    const auto catalog = ExerciseCatalog::all();
    Routine mixed = RoutineBuilder::createEmpty(
        QStringLiteral("Mixta"), QStringLiteral("Fuerza y pierna"), TrainingCategory::FullBody);
    QVERIFY(RoutineBuilder::addExercise(mixed, QStringLiteral("1"), 3, 8, 60.0, catalog));
    QVERIFY(RoutineBuilder::addExercise(mixed, QStringLiteral("3"), 3, 10, 80.0, catalog));

    QVERIFY(RoutineBuilder::isMixedRoutine(mixed, catalog));
    const RoutineSummary summary = RoutineBuilder::summarizeRoutine(mixed, catalog);
    QCOMPARE(summary.categoryLabel, QStringLiteral("Mixta"));
    QCOMPARE(summary.exerciseCount, 2);
    QCOMPARE(summary.plannedSets, 6);
    QCOMPARE(summary.descriptionPreview, QStringLiteral("Fuerza y pierna"));

    const Routine push = RoutineCatalog::demoRoutines().first();
    QVERIFY(!RoutineBuilder::isMixedRoutine(push, catalog));
    QCOMPARE(RoutineBuilder::summarizeRoutine(push, catalog).categoryLabel,
             QStringLiteral("Push"));
}

void PowerPulseTest::formattingKeepsInternalPrecision()
{
    QCOMPARE(formatKg(100000), QStringLiteral("100"));
    QCOMPARE(formatKg(82500), QStringLiteral("82.5"));
    QCOMPARE(formatKg(2250), QStringLiteral("2.25"));
    QCOMPARE(formatVolume(600000), QStringLiteral("600"));
}

void PowerPulseTest::previousSessionUsesRealDataAndCanExcludeEditedWorkout()
{
    GymSession session;
    const QDate older(2026, 11, 1);
    const QDate newer(2026, 11, 20);
    const QVector<WorkoutExercise> benchOld{
        {QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 8, 60000}, {2, 8, 62500}}}};
    const QVector<WorkoutExercise> benchNew{
        {QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 5, 65000}}}};
    const Workout first = makeWorkout(QStringLiteral("old"), older, {}, QString(), benchOld);
    const Workout second = makeWorkout(QStringLiteral("new"), newer, {}, QString(), benchNew);
    QVERIFY(session.upsertWorkout(first));
    QVERIFY(session.upsertWorkout(second));

    const auto latest = previousSessionForExercise(
        session.workouts(), QStringLiteral("1"), QDate(2026, 11, 21));
    QVERIFY(latest.found);
    QCOMPARE(latest.workout.id, QStringLiteral("new"));
    QCOMPARE(maximumWeightForExercise(latest.workout, QStringLiteral("1")), qint64(65000));

    const auto excludingEdited = previousSessionForExercise(
        session.workouts(), QStringLiteral("1"), QDate(2026, 11, 21), QStringLiteral("new"));
    QVERIFY(excludingEdited.found);
    QCOMPARE(excludingEdited.workout.id, QStringLiteral("old"));
    QCOMPARE(maximumWeightForExercise(excludingEdited.workout, QStringLiteral("1")), qint64(62500));

    const auto none = previousSessionForExercise(
        session.workouts(), QStringLiteral("missing"), QDate(2026, 11, 21));
    QVERIFY(!none.found);
}

void PowerPulseTest::filtersCombineDateRoutineAndExercise()
{
    const QDate today = QDate::currentDate();
    const QVector<Workout> workouts{
        makeWorkout(QStringLiteral("a"), today, QStringLiteral("r1"), QStringLiteral("Push"),
            {{QStringLiteral("1"), QStringLiteral("Banca"), {{1, 10, 60000}}}}),
        makeWorkout(QStringLiteral("b"), today, QStringLiteral("r2"), QStringLiteral("Legs"),
            {{QStringLiteral("3"), QStringLiteral("Sentadilla"), {{1, 10, 80000}}}}),
        makeWorkout(QStringLiteral("c"), today.addDays(-40), QStringLiteral("r1"), QStringLiteral("Push"),
            {{QStringLiteral("1"), QStringLiteral("Banca"), {{1, 8, 55000}}}})
    };

    const auto byRoutine = filterWorkouts(workouts,
        ProgressFilter{QDate(), QDate(), QString(), QStringLiteral("r1")});
    QCOMPARE(byRoutine.size(), 2);

    const auto byRoutineAndExercise = filterWorkouts(workouts,
        ProgressFilter{QDate(), QDate(), QStringLiteral("3"), QStringLiteral("r1")});
    QVERIFY(byRoutineAndExercise.isEmpty());

    const auto byDate = filterWorkouts(workouts,
        ProgressFilter{today.addDays(-7), today, QStringLiteral("1"), QString()});
    QCOMPARE(byDate.size(), 1);
    QCOMPARE(byDate.first().id, QStringLiteral("a"));

    const auto invalidRange = filterWorkouts(workouts,
        ProgressFilter{today, today.addDays(-1), QString(), QString()});
    QVERIFY(invalidRange.isEmpty());
}

void PowerPulseTest::workoutDialogPrefillsTargetsAndShowsHistory()
{
    GymSession session;
    const Routine routine = RoutineCatalog::demoRoutines().first();
    QVERIFY(session.upsertRoutine(routine));
    const Workout previous = makeWorkout(
        QStringLiteral("previous"), QDate(2026, 11, 1), routine.id, routine.name,
        {{QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 8, 60000}, {2, 8, 62500}}}});
    QVERIFY(session.upsertWorkout(previous));

    WorkoutDialog dialog(&session);
    const auto combos = dialog.findChildren<QComboBox *>();
    QCOMPARE(combos.size(), 2);
    combos.at(0)->setCurrentIndex(combos.at(0)->findData(routine.id));
    combos.at(1)->setCurrentIndex(combos.at(1)->findData(QStringLiteral("1")));

    auto *target = dialog.findChild<QLabel *>(QStringLiteral("workoutTarget"));
    QVERIFY(target);
    QVERIFY2(target->text().contains(QStringLiteral("Objetivo: 3 series")),
             target->text().toUtf8().constData());
    QVERIFY2(target->text().contains(QStringLiteral("10 repeticiones")),
             target->text().toUtf8().constData());
    QVERIFY2(target->text().contains(QStringLiteral("60 kg")),
             target->text().toUtf8().constData());

    auto *reps = dialog.findChild<QSpinBox *>(QStringLiteral("workoutReps"));
    auto *weight = dialog.findChild<QDoubleSpinBox *>(QStringLiteral("workoutWeight"));
    QVERIFY(reps && weight);
    QCOMPARE(reps->value(), 10);
    QCOMPARE(weight->value(), 60.0);

    auto *previousLabel = dialog.findChild<QLabel *>(QStringLiteral("workoutPrevious"));
    QVERIFY(previousLabel);
    QVERIFY2(previousLabel->text().contains(QStringLiteral("2026-11-01")),
             previousLabel->text().toUtf8().constData());
    QVERIFY2(previousLabel->text().contains(QStringLiteral("62.5")),
             previousLabel->text().toUtf8().constData());

    auto *save = dialog.findChild<QPushButton *>(QStringLiteral("saveWorkout"));
    QVERIFY(save);
    QVERIFY(!save->isEnabled());
}

void PowerPulseTest::workoutDialogComparesDraftAgainstPreviousSession()
{
    GymSession session;
    const Workout previous = makeWorkout(
        QStringLiteral("previous"), QDate(2026, 11, 10), {}, QString(),
        {{QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 5, 60000}}}});
    QVERIFY(session.upsertWorkout(previous));

    WorkoutDialog dialog(&session);
    const auto combos = dialog.findChildren<QComboBox *>();
    QVERIFY(combos.size() >= 2);
    combos.at(1)->setCurrentIndex(combos.at(1)->findData(QStringLiteral("1")));

    auto *comparison = dialog.findChild<QLabel *>(QStringLiteral("comparisonDelta"));
    QVERIFY(comparison);
    QCOMPARE(comparison->text(), QStringLiteral("Agrega una serie para comparar"));

    auto *weight = dialog.findChild<QDoubleSpinBox *>(QStringLiteral("workoutWeight"));
    QVERIFY(weight);
    weight->setValue(62.5);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();

    QVERIFY2(comparison->text().contains(QStringLiteral("+2.5 kg")),
             comparison->text().toUtf8().constData());
    QCOMPARE(comparison->property("trend").toString(), QStringLiteral("up"));

    auto *table = dialog.findChild<QTableWidget *>(QStringLiteral("workoutSets"));
    QVERIFY(table);
    QCOMPARE(table->rowCount(), 1);
    auto *draftWeight = qobject_cast<QDoubleSpinBox *>(table->cellWidget(0, 3));
    QVERIFY(draftWeight);
    QCOMPARE(draftWeight->value(), 62.5);
}

void PowerPulseTest::historyIsGroupedAndExpandable()
{
    GymSession session;
    Routine routine = RoutineBuilder::createEmpty(
        QStringLiteral("Push"), QString(), TrainingCategory::Push);
    routine.id = QStringLiteral("r1");
    QVERIFY(RoutineBuilder::addExercise(routine, QStringLiteral("1"), 3, 10, 60.0));
    QVERIFY(RoutineBuilder::addExercise(routine, QStringLiteral("push-02"), 3, 12, 40.0));
    QVERIFY(session.upsertRoutine(routine));

    const QDate date = QDate::currentDate().addDays(-2);
    const Workout workout = makeWorkout(
        QStringLiteral("grouped"), date, QStringLiteral("r1"), QStringLiteral("Push"),
        {{QStringLiteral("1"), QStringLiteral("Press de banca"),
          {{1, 8, 60000}, {2, 8, 62500}}},
         {QStringLiteral("push-02"), QStringLiteral("Aperturas"), {{1, 12, 40000}}}});
    QVERIFY(session.upsertWorkout(workout));

    ProgresoWidget widget(&session);
    auto *history = widget.findChild<QTableWidget *>(QStringLiteral("progressHistory"));
    QVERIFY(history);
    QCOMPARE(history->rowCount(), 1);
    QCOMPARE(history->item(0, 1)->text(), QStringLiteral("Push"));
    QCOMPARE(history->item(0, 2)->text(), QStringLiteral("2"));
    QCOMPARE(history->item(0, 3)->text(), QStringLiteral("3"));
    QCOMPARE(history->item(0, 6)->text(), QStringLiteral("1460"));

    auto *actions = history->cellWidget(0, 7);
    QVERIFY(actions);
    QPushButton *detail = nullptr;
    for (QPushButton *button : actions->findChildren<QPushButton *>()) {
        if (button->toolTip() == QStringLiteral("Ver detalle")) {
            detail = button;
            break;
        }
    }
    QVERIFY(detail);
    detail->click();
    QCOMPARE(history->rowCount(), 4);
    QVERIFY(history->item(1, 1)->text().contains(QStringLiteral("Press de banca")));
    QCOMPARE(history->item(1, 2)->text(), QStringLiteral("Serie 1"));
    QCOMPARE(history->item(1, 4)->text(), QStringLiteral("8"));
    QCOMPARE(history->item(1, 5)->text(), QStringLiteral("60"));

    detail->click();
    QCOMPARE(history->rowCount(), 1);
}

void PowerPulseTest::quickFiltersAndClearKeepViewsConsistent()
{
    GymSession session;
    Routine pushRoutine = RoutineBuilder::createEmpty(
        QStringLiteral("Push"), QString(), TrainingCategory::Push);
    pushRoutine.id = QStringLiteral("r1");
    QVERIFY(RoutineBuilder::addExercise(pushRoutine, QStringLiteral("1"), 3, 10, 60.0));
    QVERIFY(session.upsertRoutine(pushRoutine));

    Routine legsRoutine = RoutineBuilder::createEmpty(
        QStringLiteral("Legs"), QString(), TrainingCategory::Legs);
    legsRoutine.id = QStringLiteral("r2");
    QVERIFY(RoutineBuilder::addExercise(legsRoutine, QStringLiteral("3"), 3, 10, 80.0));
    QVERIFY(session.upsertRoutine(legsRoutine));

    const QDate today = QDate::currentDate();
    const Workout recent = makeWorkout(
        QStringLiteral("recent"), today.addDays(-5), QStringLiteral("r1"), QStringLiteral("Push"),
        {{QStringLiteral("1"), QStringLiteral("Banca"), {{1, 10, 60000}}}});
    const Workout old = makeWorkout(
        QStringLiteral("old"), today.addDays(-25), QStringLiteral("r2"), QStringLiteral("Legs"),
        {{QStringLiteral("3"), QStringLiteral("Sentadilla"), {{1, 10, 80000}}}});
    QVERIFY(session.upsertWorkout(recent));
    QVERIFY(session.upsertWorkout(old));

    ProgresoWidget widget(&session);
    auto *history = widget.findChild<QTableWidget *>(QStringLiteral("progressHistory"));
    QVERIFY(history);
    QCOMPARE(history->rowCount(), 2);

    QPushButton *last7 = findButton(&widget, QStringLiteral("7 días"));
    QVERIFY(last7);
    last7->click();
    QCOMPARE(history->rowCount(), 1);

    QPushButton *last30 = findButton(&widget, QStringLiteral("30 días"));
    QVERIFY(last30);
    last30->click();
    QCOMPARE(history->rowCount(), 2);

    auto combos = widget.findChildren<QComboBox *>();
    QVERIFY(combos.size() >= 2);
    QCOMPARE(combos.at(0)->objectName(), QStringLiteral("progressExercise"));
    combos.at(1)->setCurrentIndex(combos.at(1)->findData(QStringLiteral("r2")));
    QCOMPARE(history->rowCount(), 1);
    QCOMPARE(history->item(0, 1)->text(), QStringLiteral("Legs"));

    QPushButton *clear = findButton(&widget, QStringLiteral("Limpiar filtros"));
    QVERIFY(clear);
    clear->click();
    QCOMPARE(history->rowCount(), 2);
    QCOMPARE(combos.at(0)->currentIndex(), 0);
    QCOMPARE(combos.at(1)->currentIndex(), 0);
}

void PowerPulseTest::routinesDuplicateReorderAndPersist()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("powerpulse.sqlite"));

    {
        GymSession session(path);
        seedDemoRoutines(session);
        RutinasWidget widget(&session);
        auto *table = widget.findChild<QTableWidget *>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 3);
        table->setCurrentCell(1, 0);
        QCOMPARE(table->item(1, 0)->data(Qt::UserRole).toString(), QStringLiteral("push-02"));

        QPushButton *moveUp = findButton(&widget, QStringLiteral("Subir"));
        QVERIFY(moveUp);
        moveUp->click();
        QCOMPARE(table->item(0, 0)->data(Qt::UserRole).toString(), QStringLiteral("push-02"));
        QCOMPARE(session.findRoutine(QStringLiteral("routine-push"))->exercises.at(0).exerciseId,
                 QStringLiteral("push-02"));

        QPushButton *duplicate = findButton(&widget, QStringLiteral("Duplicar rutina"));
        QVERIFY(duplicate);
        duplicate->click();
        QCOMPARE(session.routines().size(), 5);
        QVERIFY(findLabelWithText(&widget, QStringLiteral("Push (copia)")));
    }

    GymSession reopened(path);
    const Routine *copied = nullptr;
    for (const auto &routine : reopened.routines()) {
        if (routine.name == QStringLiteral("Push (copia)")) {
            copied = &routine;
            break;
        }
    }
    QVERIFY(copied);
    QCOMPARE(copied->exercises.size(), 3);
    QCOMPARE(copied->exercises.at(0).exerciseId, QStringLiteral("push-02"));
    QCOMPARE(copied->exercises.at(0).reps, 10);

    const Routine *original = reopened.findRoutine(QStringLiteral("routine-push"));
    QVERIFY(original);
    QCOMPARE(original->exercises.at(0).exerciseId, QStringLiteral("push-02"));
    QVERIFY(reopened.findRoutine(copied->id) != original);
}


void PowerPulseTest::captureScreenshotsWhenRequested()
{
    const QByteArray requested = qgetenv("GYMTRACK_CAPTURE_DIR");
    if (requested.isEmpty()) {
        return;
    }

    const QDir target(QString::fromLocal8Bit(requested.constData()));
    QVERIFY(target.mkpath(QStringLiteral(".")));

    GymSession session;
    seedDemoRoutines(session);
    const Workout workout = makeWorkout(
        QStringLiteral("capture-session"), QDate::currentDate().addDays(-2),
        QStringLiteral("routine-push"), QStringLiteral("Push"),
        {{QStringLiteral("1"), QStringLiteral("Press de banca"), {{1, 8, 60000}, {2, 8, 62500}}}});
    QVERIFY(session.upsertWorkout(workout));

    RutinasWidget routines(&session);
    routines.resize(1200, 760);
    routines.show();
    QApplication::processEvents();
    QVERIFY(routines.grab().save(target.filePath(QStringLiteral("rutinas.png"))));

    ProgresoWidget progress(&session);
    progress.resize(1200, 900);
    progress.show();
    QApplication::processEvents();
    QVERIFY(progress.grab().save(target.filePath(QStringLiteral("progreso.png"))));

    WorkoutDialog dialog(&session);
    const auto combos = dialog.findChildren<QComboBox *>();
    if (combos.size() >= 2) {
        combos.at(0)->setCurrentIndex(combos.at(0)->findData(QStringLiteral("routine-push")));
        combos.at(1)->setCurrentIndex(combos.at(1)->findData(QStringLiteral("1")));
    }
    dialog.resize(860, 720);
    dialog.show();
    QApplication::processEvents();
    QVERIFY(dialog.grab().save(target.filePath(QStringLiteral("workout-dialog.png"))));
}

QTEST_MAIN(PowerPulseTest)
#include "tst_powerpulse.moc"
