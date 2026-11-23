#include <QtTest>
#include <QSet>
#include <QVector>

#include "core/ExerciseCatalog.h"
#include "core/TrainingTypes.h"

using namespace gymtrack::core;

class ExerciseCatalogTest : public QObject
{
    Q_OBJECT

private slots:
    void categories();
    void searchWithCategory();
    void uniqueIdsAndNames();
    void originalIdsPreserved();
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

QTEST_MAIN(ExerciseCatalogTest)
#include "tst_exercisecatalog.moc"
