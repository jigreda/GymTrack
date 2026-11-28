#include <QtTest>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTemporaryDir>
#include <QListWidget>
#include "ejercicios/ExerciseDialog.h"
#include "rutinas/RoutineDialogs.h"
#include "progreso/WorkoutDialog.h"
#include <QSpinBox>
#include <QDoubleSpinBox>

#include "components/SidebarWidget.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"
#include "ejercicios/EjerciciosWidget.h"
#include "progreso/ProgresoWidget.h"
#include "rutinas/RutinasWidget.h"

using namespace gymtrack;
using namespace gymtrack::core;

class UiCompatibilityTest : public QObject
{
    Q_OBJECT

private slots:
    void workoutDraftSavesMultipleSets()
    {
        GymSession session;
        WorkoutDialog dialog(&session);
        auto *add = dialog.findChild<QPushButton *>(QStringLiteral("addWorkoutSet"));
        auto *save = dialog.findChild<QPushButton *>(QStringLiteral("saveWorkout"));
        auto *table = dialog.findChild<QTableWidget *>(QStringLiteral("workoutSets"));
        QVERIFY(add && save && table);
        add->click();
        add->click();
        QCOMPARE(table->rowCount(), 2);
        QVERIFY(session.workouts().isEmpty());
        qobject_cast<QSpinBox *>(table->cellWidget(0, 2))->setValue(12);
        qobject_cast<QDoubleSpinBox *>(table->cellWidget(0, 3))->setValue(12.125);
        save->click();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(session.workouts().size(), 1);
        QCOMPARE(session.workouts().first().exercises.first().sets.size(), 2);
        QCOMPARE(session.workouts().first().exercises.first().sets.first().weightGrams, qint64(12125));
    }
    void customCatalogFlowsIntoRoutineDialog()
    {
        QTemporaryDir directory;
        GymSession session(directory.filePath(QStringLiteral("ui.sqlite")));
        ExerciseDialog dialog(&session, nullptr);
        auto *name = dialog.findChild<QLineEdit *>();
        QVERIFY(name);
        name->setText(QStringLiteral("Ejercicio personal"));
        for (auto *button : dialog.findChildren<QPushButton *>()) {
            if (button->text() == QStringLiteral("Guardar")) button->click();
        }
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        const auto saved = dialog.exercise();
        QVERIFY(session.findExercise(saved.id));
        RoutineDialog routineDialog(false, nullptr, session.exercises());
        auto *available = routineDialog.findChild<QListWidget *>(QStringLiteral("availableList"));
        QVERIFY(available);
        bool offered = false;
        for (int i = 0; i < available->count(); ++i) {
            offered |= available->item(i)->data(Qt::UserRole).toString() == saved.id;
        }
        QVERIFY(offered);
        EjerciciosWidget widget(&session, nullptr);
        auto *table = widget.findChild<QTableWidget *>();
        QCOMPARE(table->rowCount(), session.filterExercises().size());
        QVERIFY(session.archiveExercise(saved.id));
        QCOMPARE(table->rowCount(), session.filterExercises().size());
    }
    void catalogFilterUi();
    void routinesScreenShowsSelectedExercises();
    void progressScreenKeepsFilterControl();
    void sidebarKeepsNavigationAndHelp();
};

void UiCompatibilityTest::catalogFilterUi()
{
    EjerciciosWidget widget;
    QTableWidget *table = widget.findChild<QTableWidget *>();
    QVERIFY(table);
    QCOMPARE(table->columnCount(), 6);

    QPushButton *pushChip = nullptr;
    for (QPushButton *button : widget.findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("Push")
            && button->objectName() == QStringLiteral("filterChip")) {
            pushChip = button;
            break;
        }
    }
    QVERIFY(pushChip);
    pushChip->click();

    const QVector<Exercise> pushExercises = ExerciseCatalog::byCategory(TrainingCategory::Push);
    QCOMPARE(table->rowCount(), pushExercises.size());
    QCOMPARE(table->item(0, 3)->text(), QStringLiteral("PUSH"));

    QLineEdit *search = nullptr;
    for (QLineEdit *edit : widget.findChildren<QLineEdit *>()) {
        if (edit->placeholderText().contains(QStringLiteral("Buscar ejercicio"))) {
            search = edit;
            break;
        }
    }
    QVERIFY(search);
    search->setText(QStringLiteral("Press"));
    QCOMPARE(table->rowCount(),
             ExerciseCatalog::filter(TrainingCategory::Push, QStringLiteral("Press")).size());
}

void UiCompatibilityTest::routinesScreenShowsSelectedExercises()
{
    GymSession session;
    QVERIFY(session.upsertRoutine(RoutineCatalog::demoRoutines().first()));
    RutinasWidget widget(&session);
    QTableWidget *table = widget.findChild<QTableWidget *>();
    QVERIFY(table);
    QCOMPARE(table->rowCount(), 3);
    QCOMPARE(table->item(0, 0)->text(), QStringLiteral("Press de banca"));
}

void UiCompatibilityTest::progressScreenKeepsFilterControl()
{
    GymSession session;
    ProgresoWidget widget(&session);
    const QList<QComboBox *> combos = widget.findChildren<QComboBox *>();
    QVERIFY(!combos.isEmpty());
    QCOMPARE(combos.first()->count(), ExerciseCatalog::all().size() + 1);
}

void UiCompatibilityTest::sidebarKeepsNavigationAndHelp()
{
    SidebarWidget sidebar;
    QSignalSpy spy(&sidebar, &SidebarWidget::screenRequested);
    QVERIFY(spy.isValid());

    QPushButton *routinesButton = nullptr;
    QPushButton *helpButton = nullptr;
    for (QPushButton *button : sidebar.findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("Rutinas")) {
            routinesButton = button;
        } else if (button->text() == QStringLiteral("Guía rápida")) {
            helpButton = button;
        }
    }
    QVERIFY(routinesButton);
    QVERIFY(helpButton);

    routinesButton->click();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(SidebarWidget::Rutinas));
}

QTEST_MAIN(UiCompatibilityTest)
#include "tst_ui_compat.moc"
