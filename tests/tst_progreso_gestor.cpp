#include <QtTest>
#include <QCoreApplication>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUuid>

#include "core/Entrenamiento.h"
#include "core/GestorProgreso.h"

using namespace gymtrack;
using namespace gymtrack::core;

namespace {

QString uniqueConnection()
{
    return QStringLiteral("tst_gestor_") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

Entrenamiento sesion(const QString &rutinaId,
                     const QString &rutinaNombre,
                     const QDate &fecha,
                     const QString &ejercicioId,
                     const QString &ejercicioNombre,
                     double peso,
                     int repeticiones = 10)
{
    Entrenamiento entrenamiento(0, rutinaId, rutinaNombre, fecha);
    entrenamiento.addSerie(SerieRealizada(0, ejercicioId, ejercicioNombre, 1,
                                          repeticiones, peso));
    return entrenamiento;
}

} // namespace

class ProgresoGestorTest : public QObject
{
    Q_OBJECT

private slots:
    void registrarYListar();
    void editarYEliminar();
    void filtrosIndividualesYCombinados();
    void pesoMaximo();
    void evolucionCronologica();
    void validaciones();
    void senalDeCambio();
};

void ProgresoGestorTest::registrarYListar()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QVERIFY(gestor.isReady());

    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-push"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 5), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));
    QCOMPARE(gestor.entrenamientos().size(), 1);
    QCOMPARE(gestor.historial().size(), 1);
    QCOMPARE(gestor.historial().first().ejercicios, QStringLiteral("Press de banca"));
}

void ProgresoGestorTest::editarYEliminar()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-push"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 5), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));

    Entrenamiento editado = gestor.entrenamientos().first();
    const int id = editado.id();
    editado.setFecha(QDate(2026, 11, 6));
    editado.series()[0].setRepeticiones(12);
    editado.series()[0].setPesoKg(67.5);
    QVERIFY(gestor.actualizar(editado));

    const QVector<Entrenamiento> actualizados = gestor.entrenamientos();
    QCOMPARE(actualizados.size(), 1);
    QCOMPARE(actualizados.first().id(), id);
    QCOMPARE(actualizados.first().fecha(), QDate(2026, 11, 6));
    QCOMPARE(actualizados.first().series().first().repeticiones(), 12);
    QCOMPARE(actualizados.first().series().first().pesoKg(), 67.5);

    QVERIFY(gestor.eliminar(id));
    QVERIFY(gestor.entrenamientos().isEmpty());
    QVERIFY(gestor.series(id).isEmpty());
}

void ProgresoGestorTest::filtrosIndividualesYCombinados()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-push"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 1), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-push"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 15), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 70.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-legs"), QStringLiteral("Legs A"),
                                    QDate(2026, 11, 20), QStringLiteral("3"),
                                    QStringLiteral("Sentadilla"), 80.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("routine-push"), QStringLiteral("Push A"),
                                    QDate(2026, 12, 2), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 72.5)));

    QCOMPARE(gestor.buscarPorFecha(QDate(2026, 11, 15)).size(), 1);
    QCOMPARE(gestor.filtrarPorEjercicio(QStringLiteral("1")).size(), 3);
    QCOMPARE(gestor.filtrarPorEjercicio(QStringLiteral("3")).size(), 1);

    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 1);
    filtros.hasta = QDate(2026, 11, 30);
    QCOMPARE(gestor.entrenamientos(filtros).size(), 3);
    filtros.ejercicioId = QStringLiteral("1");
    QCOMPARE(gestor.entrenamientos(filtros).size(), 2);
    filtros.desde = QDate(2026, 11, 10);
    QCOMPARE(gestor.historial(filtros).size(), 1);
}

void ProgresoGestorTest::pesoMaximo()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 5), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 12), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 70.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 19), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 65.0)));

    QCOMPARE(gestor.pesoMaximo(QStringLiteral("1")), 70.0);
    const EstadisticasProgreso stats = gestor.estadisticas();
    QCOMPARE(stats.totalEntrenamientos, 3);
    QCOMPARE(stats.pesoMaximoGlobal(), 70.0);
    QCOMPARE(stats.maximos.size(), 1);
    QCOMPARE(stats.maximos.first().pesoMaxKg, 70.0);
    QCOMPARE(stats.ultimaRutina, QStringLiteral("Push A"));
    QCOMPARE(stats.ultimaFecha, QDate(2026, 11, 19));
}

void ProgresoGestorTest::evolucionCronologica()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 19), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 70.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 5), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));
    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 12), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 65.0)));

    const QVector<PuntoEvolucion> puntos = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(puntos.size(), 3);
    QCOMPARE(puntos.at(0).fecha, QDate(2026, 11, 5));
    QCOMPARE(puntos.at(0).pesoMaxKg, 60.0);
    QCOMPARE(puntos.at(1).fecha, QDate(2026, 11, 12));
    QCOMPARE(puntos.at(2).fecha, QDate(2026, 11, 19));
    QCOMPARE(puntos.at(2).pesoMaxKg, 70.0);
}

void ProgresoGestorTest::validaciones()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QString error;

    Entrenamiento vacio(0, QStringLiteral("r"), QStringLiteral("Push A"),
                        QDate(2026, 11, 5));
    QVERIFY(!gestor.registrar(vacio, &error));
    QVERIFY(error.contains(QStringLiteral("sin series")));

    Entrenamiento pesoNegativo = sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                        QDate(2026, 11, 5), QStringLiteral("1"),
                                        QStringLiteral("Press de banca"), 50.0);
    pesoNegativo.series()[0].setPesoKg(-1.0);
    QVERIFY(!gestor.registrar(pesoNegativo, &error));
    QVERIFY(error.contains(QStringLiteral("peso")));

    Entrenamiento repeticionesCero = sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                            QDate(2026, 11, 5), QStringLiteral("1"),
                                            QStringLiteral("Press de banca"), 50.0);
    repeticionesCero.series()[0].setRepeticiones(0);
    QVERIFY(!gestor.registrar(repeticionesCero, &error));
    QVERIFY(error.contains(QStringLiteral("repeticiones")));

    Entrenamiento serieCero = sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                     QDate(2026, 11, 5), QStringLiteral("1"),
                                     QStringLiteral("Press de banca"), 50.0);
    serieCero.series()[0].setNumeroSerie(0);
    QVERIFY(!gestor.registrar(serieCero, &error));
    QVERIFY(error.contains(QStringLiteral("serie")));

    QVERIFY(gestor.entrenamientos().isEmpty());
}

void ProgresoGestorTest::senalDeCambio()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("p.sqlite")), uniqueConnection());
    QSignalSpy spy(&gestor, &GestorProgreso::progresoChanged);
    QVERIFY(spy.isValid());

    QVERIFY(gestor.registrar(sesion(QStringLiteral("r"), QStringLiteral("Push A"),
                                    QDate(2026, 11, 5), QStringLiteral("1"),
                                    QStringLiteral("Press de banca"), 60.0)));
    QCOMPARE(spy.count(), 1);
    const int id = gestor.entrenamientos().first().id();
    QVERIFY(gestor.eliminar(id));
    QCOMPARE(spy.count(), 2);
}

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("GymTrackTests"));
    QCoreApplication::setApplicationName(QStringLiteral("GymTrackTests"));
    QCoreApplication app(argc, argv);
    ProgresoGestorTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_progreso_gestor.moc"
