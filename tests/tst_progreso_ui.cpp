#include <QtTest>
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QUuid>

#include "MainWindow.h"
#include "components/StatCard.h"
#include "core/GestorProgreso.h"
#include "core/TutorialPreferences.h"
#include "dashboard/DashboardWidget.h"
#include "database/DatabaseManager.h"
#include "core/GymSession.h"
#include "progreso/ProgresoWidget.h"
#include "progreso/WorkoutDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

namespace {

QString uniqueConnection()
{
    return QStringLiteral("tst_ui_") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

Entrenamiento sesionParaUi(const QDate &fecha,
                           const QString &ejercicioId,
                           const QString &ejercicioNombre,
                           double peso)
{
    Entrenamiento entrenamiento(0, QStringLiteral("routine-push"),
                                QStringLiteral("Push A"), fecha);
    entrenamiento.addSerie(SerieRealizada(0, ejercicioId, ejercicioNombre, 1, 10, peso));
    return entrenamiento;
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

QPushButton *findActionButton(QWidget *container, const QString &tooltipPrefix)
{
    for (QPushButton *button : container->findChildren<QPushButton *>()) {
        if (button->toolTip().startsWith(tooltipPrefix)) {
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
                if (QAbstractButton *yes = message->button(QMessageBox::Yes)) {
                    yes->click();
                } else {
                    message->accept();
                }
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
    void historialYEstadisticasReales();
    void filtrosEnInterfaz();
    void editarYEliminarDesdeHistorial();
    void dashboardUsaDatosReales();
    void historialSobreviveCambioDeRutina();
    void reinicioDeAplicacionPersiste();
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

void ProgresoUiTest::historialYEstadisticasReales()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 12), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 70.0)));
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 5), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 60.0)));

    ProgresoWidget widget(&session, &gestor);
    const QList<QTableWidget *> tables = widget.findChildren<QTableWidget *>();
    QCOMPARE(tables.size(), 2);
    QCOMPARE(tables.at(0)->rowCount(), 2);
    // Sin ejercicio seleccionado se muestra un resumen de récords, no una línea mezclada.
    QCOMPARE(tables.at(1)->rowCount(), 1);
    QCOMPARE(tables.at(1)->item(0, 0)->text(), QStringLiteral("12/11/2026"));

    const QList<StatCard *> cards = widget.findChildren<StatCard *>();
    QCOMPARE(cards.size(), 3);
    QCOMPARE(cards.at(0)->value(), QStringLiteral("2"));
    QCOMPARE(cards.at(1)->value(), QStringLiteral("70.0 kg"));
    QVERIFY(cards.at(2)->value().contains(QStringLiteral("Push A")));
}

void ProgresoUiTest::filtrosEnInterfaz()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 5), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 60.0)));
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 12), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 70.0)));
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 20), QStringLiteral("3"),
                                           QStringLiteral("Sentadilla"), 80.0)));

    ProgresoWidget widget(&session, &gestor);
    QTableWidget *history = widget.findChildren<QTableWidget *>().first();
    QCOMPARE(history->rowCount(), 3);

    const QList<QComboBox *> combos = widget.findChildren<QComboBox *>();
    QVERIFY(!combos.isEmpty());
    const int exerciseIndex = combos.first()->findData(QStringLiteral("1"));
    QVERIFY(exerciseIndex >= 0);
    combos.first()->setCurrentIndex(exerciseIndex);

    const QList<QDateEdit *> dates = widget.findChildren<QDateEdit *>();
    QCOMPARE(dates.size(), 2);
    dates.at(0)->setDate(QDate(2026, 11, 10));
    dates.at(1)->setDate(QDate(2026, 11, 30));

    QPushButton *apply = findButton(&widget, QStringLiteral("Aplicar filtros"));
    QVERIFY(apply);
    apply->click();
    QCOMPARE(history->rowCount(), 1);

    QPushButton *clear = findButton(&widget, QStringLiteral("Limpiar filtros"));
    QVERIFY(clear);
    clear->click();
    QCOMPARE(history->rowCount(), 3);
}

void ProgresoUiTest::editarYEliminarDesdeHistorial()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 5), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 60.0)));

    ProgresoWidget widget(&session, &gestor);
    QTableWidget *history = widget.findChildren<QTableWidget *>().first();
    QCOMPARE(history->rowCount(), 1);

    QWidget *actionsWidget = history->cellWidget(0, 6);
    QVERIFY(actionsWidget);
    QPushButton *edit = findActionButton(actionsWidget, QStringLiteral("Editar"));
    QVERIFY(edit);

    QTimer::singleShot(0, [&widget]() {
        WorkoutDialog *dialog = nullptr;
        for (WorkoutDialog *candidate : widget.findChildren<WorkoutDialog *>()) {
            dialog = candidate;
            break;
        }
        if (!dialog || dialog->editedWorkoutId() <= 0) {
            return;
        }
        QTableWidget *series = dialog->findChild<QTableWidget *>(QStringLiteral("seriesTable"));
        if (!series || series->rowCount() < 1) {
            return;
        }
        QMetaObject::invokeMethod(dialog, "onSerieCellClicked", Qt::DirectConnection,
                                  Q_ARG(int, 0), Q_ARG(int, 0));
        QDoubleSpinBox *weight = dialog->findChildren<QDoubleSpinBox *>().first();
        weight->setValue(72.5);
        if (QPushButton *update = findButton(dialog, QStringLiteral("Actualizar serie"))) {
            update->click();
        }
        acceptNextMessageBox();
        QPushButton *save = findButton(dialog, QStringLiteral("Guardar cambios"));
        if (!save) {
            save = findButton(dialog, QStringLiteral("Guardar entrenamiento"));
        }
        if (save) {
            save->click();
        }
    });
    edit->click();

    const QVector<Entrenamiento> guardados = gestor.entrenamientos();
    QCOMPARE(guardados.size(), 1);
    QCOMPARE(guardados.first().series().first().pesoKg(), 72.5);

    actionsWidget = history->cellWidget(0, 6);
    QVERIFY(actionsWidget);
    QPushButton *remove = findActionButton(actionsWidget, QStringLiteral("Eliminar"));
    QVERIFY(remove);
    acceptNextMessageBox();
    remove->click();

    QVERIFY(gestor.entrenamientos().isEmpty());
    QCOMPARE(history->rowCount(), 1);
    QVERIFY(history->item(0, 0)->text().contains(QStringLiteral("Sin entrenamientos")));
}

void ProgresoUiTest::dashboardUsaDatosReales()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    DashboardWidget dashboard(&gestor);

    const QList<StatCard *> cards = dashboard.findChildren<StatCard *>();
    QCOMPARE(cards.size(), 3);
    QCOMPARE(cards.at(2)->value(), QStringLiteral("0"));

    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 5), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 60.0)));
    QCOMPARE(cards.at(2)->value(), QStringLiteral("1"));
}

void ProgresoUiTest::historialSobreviveCambioDeRutina()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    GymSession session;
    QVERIFY(gestor.registrar(sesionParaUi(QDate(2026, 11, 5), QStringLiteral("1"),
                                           QStringLiteral("Press de banca"), 60.0)));

    const Routine *original = session.findRoutine(QStringLiteral("routine-push"));
    QVERIFY(original);
    Routine modificado = *original;
    modificado.name = QStringLiteral("Push modificado");
    modificado.exercises.clear();
    QVERIFY(session.upsertRoutine(modificado));

    ProgresoWidget widget(&session, &gestor);
    QTableWidget *history = widget.findChildren<QTableWidget *>().first();
    QCOMPARE(history->rowCount(), 1);
    QCOMPARE(history->item(0, 1)->text(), QStringLiteral("Push A"));
    QCOMPARE(history->item(0, 2)->text(), QStringLiteral("Press de banca"));
    QCOMPARE(gestor.entrenamientos().first().series().size(), 1);
}

void ProgresoUiTest::reinicioDeAplicacionPersiste()
{
    QFile::remove(database::DatabaseManager::defaultDatabasePath());
    QSettings settings;
    tutorial::markCompleted(settings, true);

    {
        MainWindow primera;
        QPushButton *registrar = nullptr;
        for (QPushButton *button : primera.findChildren<QPushButton *>()) {
            if (button->text().contains(QStringLiteral("Registrar entrenamiento"))) {
                registrar = button;
                break;
            }
        }
        QVERIFY(registrar);

        QTimer::singleShot(0, [&primera]() {
            WorkoutDialog *dialog = nullptr;
            for (WorkoutDialog *candidate : primera.findChildren<WorkoutDialog *>()) {
                dialog = candidate;
                break;
            }
            if (!dialog) {
                return;
            }
            const QList<QComboBox *> combos = dialog->findChildren<QComboBox *>();
            const int index = combos.at(0)->findData(QStringLiteral("routine-push"));
            if (index >= 0) {
                combos.at(0)->setCurrentIndex(index);
            }
            QDoubleSpinBox *weight = dialog->findChildren<QDoubleSpinBox *>().first();
            weight->setValue(55.0);
            if (QPushButton *add = findButton(dialog, QStringLiteral("Agregar serie"))) {
                add->click();
            }
            acceptNextMessageBox();
            if (QPushButton *save = findButton(dialog, QStringLiteral("Guardar entrenamiento"))) {
                save->click();
            }
        });
        registrar->click();
    }

    MainWindow segunda;
    ProgresoWidget *progreso = segunda.findChild<ProgresoWidget *>();
    QVERIFY(progreso);
    QTableWidget *historial = progreso->findChildren<QTableWidget *>().first();
    QCOMPARE(historial->rowCount(), 1);
    QVERIFY(historial->item(0, 5)->text().contains(QStringLiteral("55.0")));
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
