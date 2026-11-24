#include <QtTest>

#include "core/Entrenamiento.h"
#include "core/ProgresoModels.h"
#include "core/SerieRealizada.h"

using namespace gymtrack::core;

class ProgresoModelosTest : public QObject
{
    Q_OBJECT

private slots:
    void serieValida();
    void validacionesDeSerie();
    void entrenamientoNumerayEliminaSeries();
    void entrenamientoVacioEsInvalido();
    void filtrosInvalidos();
};

void ProgresoModelosTest::serieValida()
{
    const SerieRealizada serie(7, QStringLiteral("1"), QStringLiteral("Press de banca"),
                               1, 10, 60.0, 3);
    QVERIFY(serie.isValid());
    QCOMPARE(serie.entrenamientoId(), 7);
    QCOMPARE(serie.ejercicioId(), QStringLiteral("1"));
    QCOMPARE(serie.numeroSerie(), 1);
    QCOMPARE(serie.repeticiones(), 10);
    QCOMPARE(serie.pesoKg(), 60.0);
}

void ProgresoModelosTest::validacionesDeSerie()
{
    SerieRealizada serie(1, QString(), QStringLiteral("Sin id"), 1, 10, 10.0);
    QVERIFY(!serie.isValid());
    QVERIFY(serie.validationError().contains(QStringLiteral("ejercicio")));

    serie.setEjercicioId(QStringLiteral("1"));
    serie.setNumeroSerie(0);
    QVERIFY(!serie.isValid());
    QVERIFY(serie.validationError().contains(QStringLiteral("serie")));

    serie.setNumeroSerie(1);
    serie.setRepeticiones(0);
    QVERIFY(!serie.isValid());
    QVERIFY(serie.validationError().contains(QStringLiteral("repeticiones")));

    serie.setRepeticiones(10);
    serie.setPesoKg(-1.0);
    QVERIFY(!serie.isValid());
    QVERIFY(serie.validationError().contains(QStringLiteral("peso")));
}

void ProgresoModelosTest::entrenamientoNumerayEliminaSeries()
{
    Entrenamiento entrenamiento(1, QStringLiteral("routine-push"),
                                QStringLiteral("Push A"), QDate(2026, 11, 5));
    QVERIFY(entrenamiento.addSerie(
        SerieRealizada(0, QStringLiteral("1"), QStringLiteral("Press de banca"), 0, 10, 60.0)));
    QVERIFY(entrenamiento.addSerie(
        SerieRealizada(0, QStringLiteral("1"), QStringLiteral("Press de banca"), 0, 8, 65.0)));
    QCOMPARE(entrenamiento.series().size(), 2);
    QCOMPARE(entrenamiento.series().at(0).numeroSerie(), 1);
    QCOMPARE(entrenamiento.series().at(1).numeroSerie(), 2);
    QCOMPARE(entrenamiento.series().at(0).entrenamientoId(), 1);

    QString error;
    QVERIFY(!entrenamiento.addSerie(
        SerieRealizada(0, QStringLiteral("1"), QStringLiteral("Press de banca"), 1, 10, 70.0),
        &error));
    QVERIFY(error.contains(QStringLiteral("ya existe")));

    QVERIFY(entrenamiento.removeSerie(0));
    QCOMPARE(entrenamiento.series().size(), 1);
    QCOMPARE(entrenamiento.series().first().numeroSerie(), 2);
    QVERIFY(entrenamiento.isValid());
}

void ProgresoModelosTest::entrenamientoVacioEsInvalido()
{
    Entrenamiento entrenamiento(0, QStringLiteral("routine-push"),
                                QStringLiteral("Push A"), QDate(2026, 11, 5));
    QString error;
    QVERIFY(!entrenamiento.isValid(&error));
    QVERIFY(error.contains(QStringLiteral("sin series")));
}

void ProgresoModelosTest::filtrosInvalidos()
{
    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 30);
    filtros.hasta = QDate(2026, 11, 1);
    QString error;
    QVERIFY(!filtros.esValido(&error));
    QVERIFY(error.contains(QStringLiteral("inicial")));

    filtros.hasta = QDate(2026, 12, 1);
    QVERIFY(filtros.esValido());
}

QTEST_MAIN(ProgresoModelosTest)
#include "tst_progreso_modelos.moc"
