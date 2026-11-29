#include <QtTest>
#include <QComboBox>
#include <QLabel>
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
#include <QDateEdit>
#include "dashboard/DashboardWidget.h"
#include "components/StatCard.h"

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
    void historyAndDashboardRefreshFromRealData()
    {
        GymSession session;
        ProgresoWidget progress(&session);
        DashboardWidget dashboard(&session, nullptr);
        auto *history = progress.findChild<QTableWidget *>(QStringLiteral("progressHistory"));
        auto *recent = dashboard.findChild<QTableWidget *>(QStringLiteral("dashboardRecent"));
        auto *count = dashboard.findChild<StatCard *>(QStringLiteral("dashboardWorkoutCount"));
        QVERIFY(history && recent && count);
        QCOMPARE(history->rowCount(), 0);
        QCOMPARE(recent->rowCount(), 0);
        QCOMPARE(count->value(), QStringLiteral("0"));
        Workout workout{QStringLiteral("live"), QDate::currentDate(), {}, {}, {},
            {{QStringLiteral("1"), {}, {{1, 10, 60000}, {2, 8, 62500}}}}};
        QVERIFY2(session.upsertWorkout(workout), qPrintable(session.lastError()));
        QCOMPARE(history->rowCount(), 1); // historial agrupado: una sesión, una fila
        QCOMPARE(recent->rowCount(), 1);
        QCOMPARE(count->value(), QStringLiteral("1"));
        auto *exercise = progress.findChild<QComboBox *>(QStringLiteral("progressExercise"));
        exercise->setCurrentIndex(exercise->findData(QStringLiteral("2")));
        QCOMPARE(history->rowCount(), 0);
        exercise->setCurrentIndex(0);
        QCOMPARE(history->rowCount(), 1);
        QVERIFY(session.removeWorkout(workout.id));
        QCOMPARE(history->rowCount(), 0);
        QCOMPARE(count->value(), QStringLiteral("0"));
    }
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
    void localUserProfilePersistsAndUpdatesSidebar();
    void externalSearchFiltersExercisesAndRoutines();
    void copyPreviousSetsAndExportButtonState();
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

void UiCompatibilityTest::localUserProfilePersistsAndUpdatesSidebar()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("profile.sqlite"));

    {
        GymSession session(path);
        QCOMPARE(session.userName(), QStringLiteral("Usuario local"));
        QSignalSpy spy(&session, &GymSession::userProfileChanged);
        QVERIFY(!session.updateUserName(QStringLiteral("   ")));
        QCOMPARE(spy.count(), 0);
        QVERIFY(session.updateUserName(QStringLiteral("Wilber")));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(session.userName(), QStringLiteral("Wilber"));

        SidebarWidget sidebar;
        sidebar.setProfileName(session.userName());
        auto *footerTitle = sidebar.findChild<QLabel *>(QStringLiteral("footerTitle"));
        QVERIFY(footerTitle);
        QCOMPARE(footerTitle->text(), QStringLiteral("Wilber"));
    }

    GymSession reopened(path);
    QCOMPARE(reopened.userName(), QStringLiteral("Wilber"));
}

void UiCompatibilityTest::externalSearchFiltersExercisesAndRoutines()
{
    GymSession session;
    QVERIFY(session.importRoutineTemplates());

    EjerciciosWidget ejercicios(&session, nullptr);
    ejercicios.applyExternalSearch(QStringLiteral("Sentadilla"));
    auto *table = ejercicios.findChild<QTableWidget *>(QStringLiteral("exercisesTable"));
    QVERIFY(table);
    QCOMPARE(table->rowCount(), ExerciseCatalog::filter(TrainingCategory::All, QStringLiteral("Sentadilla")).size());

    RutinasWidget rutinas(&session, nullptr);
    rutinas.applyExternalSearch(QStringLiteral("Pull"));
    auto *searchEdit = rutinas.findChild<QLineEdit *>(QStringLiteral("formInput"));
    QVERIFY(searchEdit);
    QCOMPARE(searchEdit->text(), QStringLiteral("Pull"));
}

void UiCompatibilityTest::copyPreviousSetsAndExportButtonState()
{
    GymSession session;
    ProgresoWidget progress(&session);
    auto *exportBtn = progress.findChild<QPushButton *>(QStringLiteral("exportProgressCsv"));
    QVERIFY(exportBtn);
    QVERIFY(!exportBtn->isEnabled()); // sin registros

    // Sin historial previo, "Copiar última sesión" está deshabilitado.
    {
        WorkoutDialog emptyDialog(&session);
        auto *copyBtn = emptyDialog.findChild<QPushButton *>(QStringLiteral("copyPreviousSets"));
        QVERIFY(copyBtn);
        QVERIFY(!copyBtn->isEnabled());
    }

    // Registramos una sesión anterior para Press de banca ("1").
    Workout previous{QStringLiteral("prev-1"), QDate::currentDate().addDays(-2), {}, {}, {},
        {{QStringLiteral("1"), {}, {{1, 10, 60000}, {2, 8, 65000}}}}};
    QVERIFY(session.upsertWorkout(previous));
    QVERIFY(exportBtn->isEnabled()); // ahora hay registros filtrados

    WorkoutDialog dialog(&session);
    auto *copyBtn = dialog.findChild<QPushButton *>(QStringLiteral("copyPreviousSets"));
    auto *table = dialog.findChild<QTableWidget *>(QStringLiteral("workoutSets"));
    QVERIFY(copyBtn && table);
    QVERIFY(copyBtn->isEnabled());
    QCOMPARE(table->rowCount(), 0);

    copyBtn->click();
    QCOMPARE(table->rowCount(), 2);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(0, 1))->value(), 1);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(0, 2))->value(), 10);
    QCOMPARE(qobject_cast<QDoubleSpinBox *>(table->cellWidget(0, 3))->value(), 60.0);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(1, 1))->value(), 2);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(1, 2))->value(), 8);
    QCOMPARE(qobject_cast<QDoubleSpinBox *>(table->cellWidget(1, 3))->value(), 65.0);

    // Copiar una segunda vez continúa la numeración sin duplicar series.
    copyBtn->click();
    QCOMPARE(table->rowCount(), 4);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(2, 1))->value(), 3);
    QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(3, 1))->value(), 4);
}

QTEST_MAIN(UiCompatibilityTest)
#include "tst_ui_compat.moc"
