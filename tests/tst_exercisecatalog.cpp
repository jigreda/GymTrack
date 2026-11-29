#include <QtTest>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QVector>

#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"
#include "core/TrainingTypes.h"
#include "ejercicios/EjerciciosWidget.h"
#include "ejercicios/ExerciseDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

class ExerciseCatalogTest : public QObject
{
    Q_OBJECT

private slots:
    void categories();
    void searchWithCategory();
    void uniqueIdsAndNames();
    void originalIdsPreserved();
    void validationDuplicateAndDisplayCode();
    void archiveRestoreAndUsagePersistence();
    void exercisesUiEmptyStateArchivedAndDialogValidation();
};

void ExerciseCatalogTest::categories()
{
    const QVector<Exercise> all = ExerciseCatalog::all();
    const QVector<Exercise> push = ExerciseCatalog::byCategory(TrainingCategory::Push);
    const QVector<Exercise> pull = ExerciseCatalog::byCategory(TrainingCategory::Pull);
    const QVector<Exercise> legs = ExerciseCatalog::byCategory(TrainingCategory::Legs);

    QVERIFY(push.size() > 0);
    QVERIFY(pull.size() > 0);
    QVERIFY(legs.size() > 0);
    QCOMPARE(all.size(), push.size() + pull.size() + legs.size());
    QCOMPARE(ExerciseCatalog::filter(TrainingCategory::All).size(), all.size());

    for (const Exercise &exercise : push) {
        QCOMPARE(exercise.category, TrainingCategory::Push);
    }
    for (const Exercise &exercise : pull) {
        QCOMPARE(exercise.category, TrainingCategory::Pull);
    }
    for (const Exercise &exercise : legs) {
        QCOMPARE(exercise.category, TrainingCategory::Legs);
    }
}

void ExerciseCatalogTest::searchWithCategory()
{
    const QVector<Exercise> pushPress =
            ExerciseCatalog::filter(TrainingCategory::Push, QStringLiteral("Press"));
    QVERIFY(pushPress.size() >= 2);
    for (const Exercise &exercise : pushPress) {
        QCOMPARE(exercise.category, TrainingCategory::Push);
        QVERIFY2(exercise.name.contains(QStringLiteral("Press"), Qt::CaseInsensitive),
                 qPrintable(exercise.name));
    }

    const QVector<Exercise> pullPress =
            ExerciseCatalog::filter(TrainingCategory::Pull, QStringLiteral("Press"));
    QVERIFY2(pullPress.isEmpty(), "Press no debe devolver ejercicios Pull");

    const QVector<Exercise> squats =
            ExerciseCatalog::filter(TrainingCategory::All, QStringLiteral("Sentadilla"));
    QVERIFY(squats.size() >= 2);
    for (const Exercise &exercise : squats) {
        QCOMPARE(exercise.category, TrainingCategory::Legs);
    }
}

void ExerciseCatalogTest::uniqueIdsAndNames()
{
    QSet<QString> ids;
    QSet<QString> names;
    for (const Exercise &exercise : ExerciseCatalog::all()) {
        QVERIFY2(!ids.contains(exercise.id), qPrintable(exercise.id));
        QVERIFY2(!names.contains(exercise.name), qPrintable(exercise.name));
        ids.insert(exercise.id);
        names.insert(exercise.name);
    }
}

void ExerciseCatalogTest::originalIdsPreserved()
{
    for (const QString &id : {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
                              QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6")}) {
        QVERIFY2(ExerciseCatalog::contains(id), qPrintable(id));
    }
    QCOMPARE(ExerciseCatalog::findById(QStringLiteral("1"))->name,
             QStringLiteral("Press de banca"));
    QCOMPARE(ExerciseCatalog::findById(QStringLiteral("2"))->category,
             TrainingCategory::Pull);
    QCOMPARE(ExerciseCatalog::findById(QStringLiteral("3"))->category,
             TrainingCategory::Legs);
}

void ExerciseCatalogTest::validationDuplicateAndDisplayCode()
{
    Exercise invalid;
    QVERIFY(!ExerciseCatalog::validationError(invalid).isEmpty());

    Exercise valid{QStringLiteral("custom-1"), QStringLiteral("Press con mancuernas"),
                   MuscleGroup::Chest, QStringLiteral("Pecho"), TrainingCategory::Push, false};
    QVERIFY(ExerciseCatalog::validationError(valid).isEmpty());

    Exercise duplicateName = valid;
    duplicateName.id = QStringLiteral("custom-2");
    duplicateName.name = QStringLiteral("  press con mancuernas  ");
    QVERIFY(ExerciseCatalog::hasDuplicateActiveName(duplicateName, {valid}));
    QVERIFY(!ExerciseCatalog::hasDuplicateActiveName(valid, {valid}));

    Exercise archived = valid;
    archived.archived = true;
    QVERIFY(!ExerciseCatalog::hasDuplicateActiveName(duplicateName, {archived}));

    QCOMPARE(ExerciseCatalog::filter(TrainingCategory::All, {}, MuscleGroup::All, {archived}, false).size(), 0);
    QCOMPARE(ExerciseCatalog::filter(TrainingCategory::All, {}, MuscleGroup::All, {archived}, true).size(), 1);

    QCOMPARE(ExerciseCatalog::displayCode(QStringLiteral("push-02")), QStringLiteral("push-02"));
    QCOMPARE(ExerciseCatalog::displayCode(QStringLiteral("86a6c1b5-8bf6-42ff-b908-a2a61c1b42e7")),
             QStringLiteral("USR-86A6C1"));
}

void ExerciseCatalogTest::archiveRestoreAndUsagePersistence()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString dbPath = dir.filePath(QStringLiteral("exercises.sqlite"));

    {
        GymSession session(dbPath);
        const Routine push = RoutineCatalog::demoRoutines().first();
        QVERIFY(session.upsertRoutine(push));
        Workout workout{QStringLiteral("w-usage"), QDate::currentDate(), push.id, {}, {},
            {{QStringLiteral("1"), {}, {{1, 10, 60000}}}}};
        QVERIFY(session.upsertWorkout(workout));

        const ExerciseUsage usage = session.exerciseUsage(QStringLiteral("1"));
        QCOMPARE(usage.routineCount, 1);
        QCOMPARE(usage.workoutCount, 1);

        QCOMPARE(session.archivedExerciseCount(), 0);
        QVERIFY(session.archiveExercise(QStringLiteral("1")));
        QCOMPARE(session.archivedExerciseCount(), 1);
        QVERIFY(!session.restoreExercise(QStringLiteral("2"))); // no estaba archivado
        QVERIFY(session.restoreExercise(QStringLiteral("1")));
        QCOMPARE(session.archivedExerciseCount(), 0);
    }

    // Verificar persistencia al reabrir SQLite.
    GymSession reopened(dbPath);
    const Exercise *restored = reopened.findExercise(QStringLiteral("1"));
    QVERIFY(restored);
    QVERIFY(!restored->archived);
}

void ExerciseCatalogTest::exercisesUiEmptyStateArchivedAndDialogValidation()
{
    GymSession session;
    EjerciciosWidget widget(&session, nullptr);
    auto *table = widget.findChild<QTableWidget *>(QStringLiteral("exercisesTable"));
    auto *empty = widget.findChild<QLabel *>(QStringLiteral("emptyStateLabel"));
    auto *showArchived = widget.findChild<QCheckBox *>(QStringLiteral("showArchivedExercises"));
    auto *search = widget.findChild<QLineEdit *>(QStringLiteral("searchEdit"));
    QVERIFY(table && empty && showArchived && search);

    const int initialCount = table->rowCount();
    QVERIFY(initialCount > 0);
    QVERIFY(empty->isHidden());

    // Búsqueda sin resultados muestra estado vacío.
    search->setText(QStringLiteral("ZZZ_NO_EXISTE_999"));
    QCOMPARE(table->rowCount(), 0);
    QVERIFY(!empty->isHidden());
    QVERIFY(table->isHidden());
    search->clear();
    QCOMPARE(table->rowCount(), initialCount);
    QVERIFY(empty->isHidden());

    // Archivar y restaurar desde la UI.
    QVERIFY(session.archiveExercise(QStringLiteral("1")));
    QCOMPARE(table->rowCount(), initialCount - 1);
    QVERIFY(showArchived->text().contains(QStringLiteral("(1)")));

    showArchived->setChecked(true);
    QCOMPARE(table->rowCount(), initialCount);

    QPushButton *restoreBtn = nullptr;
    for (auto *btn : table->findChildren<QPushButton *>()) {
        if (btn->property("exerciseId").toString() == QStringLiteral("1")) {
            restoreBtn = btn;
            break;
        }
    }
    QVERIFY(restoreBtn);
    restoreBtn->click();
    QCOMPARE(session.archivedExerciseCount(), 0);

    // ExerciseDialog deshabilita Guardar cuando el nombre está vacío o duplicado.
    ExerciseDialog dialog(&session, nullptr);
    auto *nameInput = dialog.findChild<QLineEdit *>(QStringLiteral("formInput"));
    QPushButton *saveButton = nullptr;
    for (auto *btn : dialog.findChildren<QPushButton *>()) {
        if (btn->text() == QStringLiteral("Guardar")) {
            saveButton = btn;
            break;
        }
    }
    QVERIFY(nameInput && saveButton);
    QVERIFY(!saveButton->isEnabled()); // vacío

    nameInput->setText(QStringLiteral("Press de banca"));
    QVERIFY(!saveButton->isEnabled()); // duplicado activo

    nameInput->setText(QStringLiteral("Press inclinado con mancuernas"));
    QVERIFY(saveButton->isEnabled()); // válido y único
}

QTEST_MAIN(ExerciseCatalogTest)
#include "tst_exercisecatalog.moc"
