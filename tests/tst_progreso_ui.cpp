#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QUuid>

#include "core/GestorProgreso.h"
#include "core/GymSession.h"
#include "progreso/WorkoutDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

namespace {

QString uniqueConnection()
{
    return QStringLiteral("tst_ui_") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QPushButton *findButton(QWidget *parent, const QString &text)
{
    for (QPushButton *button : parent->findChildren<QPushButton *>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

void acceptNextMessageBox()
{
    QTimer::singleShot(0, []() {
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *message = qobject_cast<QMessageBox *>(widget)) {
                message->accept();
                return;
            }
        }
    });
}

} // namespace

class ProgresoUiTest : public QObject
{
    Q_OBJECT

private slots:
    void registroConVariasSeries();
    void soloEjerciciosDeLaRutina();
    void rutinaVaciaNoRegistra();
};

void ProgresoUiTest::registroConVariasSeries()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);

    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    QCOMPARE(combos.size(), 2);
    const int pushIndex = combos.at(0)->findData(QStringLiteral("routine-push"));
    QVERIFY(pushIndex >= 0);
    combos.at(0)->setCurrentIndex(pushIndex);

    const QList<QSpinBox *> spins = dialog.findChildren<QSpinBox *>();
    QVERIFY(spins.size() >= 2);
    const QList<QDoubleSpinBox *> weights = dialog.findChildren<QDoubleSpinBox *>();
    QVERIFY(!weights.isEmpty());

    spins.at(1)->setValue(10);
    weights.first()->setValue(60.0);
    QPushButton *add = findButton(&dialog, QStringLiteral("Agregar serie"));
    QVERIFY(add);
    add->click();

    weights.first()->setValue(65.0);
    add->click();

    QTableWidget *table = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QVERIFY(table);
    QCOMPARE(table->rowCount(), 2);

    QPushButton *save = findButton(&dialog, QStringLiteral("Guardar entrenamiento"));
    QVERIFY(save);
    acceptNextMessageBox();
    save->click();

    const QVector<Entrenamiento> guardados = gestor.entrenamientos();
    QCOMPARE(guardados.size(), 1);
    QCOMPARE(guardados.first().series().size(), 2);
    QCOMPARE(guardados.first().series().at(0).pesoKg(), 60.0);
    QCOMPARE(guardados.first().series().at(1).pesoKg(), 65.0);
    QCOMPARE(guardados.first().series().at(1).numeroSerie(), 2);
}

void ProgresoUiTest::soloEjerciciosDeLaRutina()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    const Routine *push = session.findRoutine(QStringLiteral("routine-push"));
    QVERIFY(push);

    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    const int pushIndex = combos.at(0)->findData(QStringLiteral("routine-push"));
    combos.at(0)->setCurrentIndex(pushIndex);

    QVector<QString> ids;
    for (int i = 0; i < combos.at(1)->count(); ++i) {
        ids.append(combos.at(1)->itemData(i).toString());
    }
    QCOMPARE(ids.size(), push->exercises.size());
    QVERIFY(!ids.contains(QStringLiteral("push-03")));
    for (const RoutineExercise &config : push->exercises) {
        QVERIFY(ids.contains(config.exerciseId));
    }
}

void ProgresoUiTest::rutinaVaciaNoRegistra()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;

    Routine vacia = RoutineBuilder::createEmpty(QStringLiteral("Sin ejercicios"),
                                                QString(), TrainingCategory::Push);
    QVERIFY(session.upsertRoutine(vacia));

    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    const int index = combos.at(0)->findData(vacia.id);
    QVERIFY(index >= 0);
    combos.at(0)->setCurrentIndex(index);
    QCOMPARE(combos.at(1)->count(), 0);

    QPushButton *add = findButton(&dialog, QStringLiteral("Agregar serie"));
    QVERIFY(add);
    acceptNextMessageBox();
    add->click();

    QPushButton *save = findButton(&dialog, QStringLiteral("Guardar entrenamiento"));
    QVERIFY(save);
    acceptNextMessageBox();
    save->click();

    QVERIFY(gestor.entrenamientos().isEmpty());
}

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("GymTrackTests"));
    QCoreApplication::setApplicationName(QStringLiteral("GymTrackTests"));
    QApplication app(argc, argv);
    ProgresoUiTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_progreso_ui.moc"
