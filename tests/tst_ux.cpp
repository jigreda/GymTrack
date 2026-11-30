#include <QtTest>

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTableWidget>

#include "components/Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"
#include "core/RoutineModels.h"
#include "dashboard/DashboardWidget.h"
#include "ejercicios/EjerciciosWidget.h"
#include "ejercicios/ExerciseDialog.h"
#include "progreso/ProgresoWidget.h"
#include "progreso/WorkoutDialog.h"
#include "rutinas/RutinasWidget.h"
#include "tutorial/WelcomeTutorialDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

namespace {

QPushButton *findButton(QWidget *parent, const QString &text)
{
    for (QPushButton *button : parent->findChildren<QPushButton *>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QLabel *findLabelContaining(QWidget *parent, const QString &objectName, const QString &needle)
{
    for (QLabel *label : parent->findChildren<QLabel *>(objectName)) {
        if (label->text().contains(needle)) {
            return label;
        }
    }
    return nullptr;
}

} // namespace

class UxTest : public QObject
{
    Q_OBJECT

private slots:
    void dashboardExposesClearQuickActions()
    {
        GymSession session;
        DashboardWidget dashboard(&session, nullptr);
        QSignalSpy navigation(&dashboard, &DashboardWidget::screenRequested);

        auto *explore = dashboard.findChild<QPushButton *>(QStringLiteral("dashboardExplore"));
        auto *create = dashboard.findChild<QPushButton *>(QStringLiteral("dashboardCreateRoutine"));
        auto *progress = dashboard.findChild<QPushButton *>(QStringLiteral("dashboardProgress"));
        auto *stats = dashboard.findChild<QWidget *>(QStringLiteral("dashboardStats"));
        auto *quick = dashboard.findChild<QWidget *>(QStringLiteral("quickActions"));
        QVERIFY(explore && create && progress && stats && quick);
        QVERIFY(explore->minimumHeight() >= 38);
        QVERIFY(quick->findChildren<QPushButton *>().size() >= 3);

        explore->click();
        create->click();
        progress->click();
        QCOMPARE(navigation.count(), 3);
        QCOMPARE(navigation.at(0).at(0).toInt(), 1);
        QCOMPARE(navigation.at(1).at(0).toInt(), 2);
        QCOMPARE(navigation.at(2).at(0).toInt(), 3);
    }

    void catalogSeparatesSearchFromFilters()
    {
        GymSession session;
        EjerciciosWidget widget(&session, nullptr);
        auto *status = widget.findChild<QLabel *>(QStringLiteral("filterStatus"));
        auto *search = widget.findChild<QWidget *>(QStringLiteral("searchBox"));
        auto *table = widget.findChild<QTableWidget *>(QStringLiteral("exercisesTable"));
        QVERIFY(status && search && table);
        QVERIFY(status->text().contains(QStringLiteral("Categoría activa")));
        QVERIFY(table->columnWidth(0) >= 80);
        QVERIFY(table->columnWidth(5) >= 100);

        const auto actionButtons = table->findChildren<QPushButton *>(QStringLiteral("tableActionButton"));
        QVERIFY(!actionButtons.isEmpty());
        for (QPushButton *button : actionButtons) {
            QVERIFY(button->minimumWidth() >= 32);
            QVERIFY(button->minimumHeight() >= 32);
        }

        auto *chip = widget.findChild<QPushButton *>(QStringLiteral("filterChip"));
        QVERIFY(chip);
        chip->click();
        QVERIFY(status->text().contains(QStringLiteral("Categoría activa")));
    }

    void exerciseFormShowsValidationNearName()
    {
        GymSession session;
        ExerciseDialog dialog(&session, nullptr);
        auto *required = findLabelContaining(&dialog, QStringLiteral("fieldHint"),
                                             QStringLiteral("obligatorio"));
        auto *nameError = findLabelContaining(&dialog, QStringLiteral("fieldError"),
                                              QStringLiteral("nombre"));
        QVERIFY(required);
        QVERIFY(nameError);

        auto *name = dialog.findChild<QLineEdit *>(QStringLiteral("formInput"));
        QVERIFY(name);
        name->setText(QStringLiteral("Ejercicio UX"));
        QVERIFY(findLabelContaining(&dialog, QStringLiteral("fieldHint"),
                                    QStringLiteral("Nombre visible")));
    }

    void routinesShowSelectedExerciseAndStableActions()
    {
        GymSession session;
        Routine routine = RoutineBuilder::createEmpty(
            QStringLiteral("Push UX"), QString(), TrainingCategory::Push);
        routine.id = QStringLiteral("ux-routine");
        const QString exerciseId = ExerciseCatalog::all().first().id;
        QVERIFY(RoutineBuilder::addExercise(routine, exerciseId, 3, 10, 50.0));
        QVERIFY(session.upsertRoutine(routine));

        RutinasWidget widget(&session);
        auto *indicator = widget.findChild<QLabel *>(QStringLiteral("selectedExerciseIndicator"));
        auto *table = widget.findChild<QTableWidget *>(QStringLiteral("detailTable"));
        if (!table) {
            table = widget.findChild<QTableWidget *>();
        }
        QVERIFY(indicator);
        QVERIFY(table);
        QVERIFY(!indicator->text().isEmpty());

        table->setCurrentCell(0, 0);
        const core::Exercise *exercise = session.findExercise(exerciseId);
        QVERIFY(exercise);
        QVERIFY(indicator->text().contains(exercise->name));

        for (const char *name : {"routineDuplicate", "routineMoveUp", "routineMoveDown"}) {
            auto *button = widget.findChild<QPushButton *>(QString::fromLatin1(name));
            QVERIFY(button);
            QVERIFY(button->minimumHeight() >= 34);
        }
    }

    void workoutFormKeepsEditableFieldsRoomy()
    {
        GymSession session;
        WorkoutDialog dialog(&session);
        auto *summaryCard = dialog.findChild<QFrame *>(QStringLiteral("workoutSummaryCard"));
        auto *summary = dialog.findChild<QLabel *>(QStringLiteral("workoutSummary"));
        auto *table = dialog.findChild<QTableWidget *>(QStringLiteral("workoutSets"));
        auto *setSpin = dialog.findChild<QSpinBox *>(QStringLiteral("workoutSetNumber"));
        auto *repsSpin = dialog.findChild<QSpinBox *>(QStringLiteral("workoutReps"));
        auto *weightSpin = dialog.findChild<QDoubleSpinBox *>(QStringLiteral("workoutWeight"));
        QVERIFY(summaryCard && summary && table && setSpin && repsSpin && weightSpin);
        QVERIFY(setSpin->minimumHeight() >= 34);
        QVERIFY(repsSpin->minimumHeight() >= 34);
        QVERIFY(weightSpin->minimumHeight() >= 34);
        QVERIFY(table->columnWidth(2) >= 100);
        QVERIFY(table->columnWidth(3) >= 120);
        QVERIFY(summary->text().contains(QStringLiteral("Series")));

        auto *add = dialog.findChild<QPushButton *>(QStringLiteral("addWorkoutSet"));
        QVERIFY(add);
        add->click();
        QCOMPARE(table->rowCount(), 1);
        QVERIFY(table->item(0, 0)->font().bold());
        QVERIFY(summary->text().contains(QStringLiteral("Series: 1")));
    }

    void tutorialProgressAndButtonsAreClear()
    {
        WelcomeTutorialDialog dialog;
        auto *progress = dialog.findChild<QProgressBar *>(QStringLiteral("tutorialProgress"));
        QVERIFY(progress);
        QCOMPARE(progress->minimum(), 1);
        QCOMPARE(progress->maximum(), 5);
        QCOMPARE(progress->value(), 1);
        QCOMPARE(dialog.findChildren<QLabel *>(QStringLiteral("tutorialLead")).size(), 5);

        auto *next = findButton(&dialog, QStringLiteral("Siguiente"));
        auto *previous = findButton(&dialog, QStringLiteral("Anterior"));
        auto *skip = findButton(&dialog, QStringLiteral("Omitir"));
        QVERIFY(next && previous && skip);
        QVERIFY(!previous->isEnabled());
        next->click();
        QCOMPARE(progress->value(), 2);
        QVERIFY(previous->isEnabled());
        previous->click();
        QCOMPARE(progress->value(), 1);
    }

    void powerPulseStyleSheetExposesNewStates()
    {
        const QString qss = theme::styleSheet();
        QVERIFY(qss.contains(QStringLiteral("dashboardStats")));
        QVERIFY(qss.contains(QStringLiteral("filterStatus")));
        QVERIFY(qss.contains(QStringLiteral("selectedExerciseIndicator")));
        QVERIFY(qss.contains(QStringLiteral("workoutSummaryCard")));
        QVERIFY(qss.contains(QStringLiteral("tutorialProgress")));
    }
};

QTEST_MAIN(UxTest)
#include "tst_ux.moc"
