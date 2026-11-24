#include <QtTest>

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringConverter>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QUuid>

#include "LineChartWidget.h"
#include "MainWindow.h"
#include "components/StatCard.h"
#include "core/ExerciseCatalog.h"
#include "core/GestorProgreso.h"
#include "core/GymSession.h"
#include "core/HistorialCsvExporter.h"
#include "core/ProgresoCalculos.h"
#include "core/TutorialPreferences.h"
#include "database/DatabaseManager.h"
#include "progreso/ProgresoWidget.h"
#include "progreso/SessionDetailDialog.h"
#include "progreso/WorkoutDialog.h"

using namespace gymtrack;
using namespace gymtrack::core;

namespace {

QString uniqueConnection(const QString &prefijo)
{
    return prefijo + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

SerieRealizada serie(const QString &id,
                     const QString &nombre,
                     int numero,
                     int reps,
                     double peso)
{
    return SerieRealizada(0, id, nombre, numero, reps, peso);
}

Entrenamiento sesion(const QDate &fecha,
                     const QVector<SerieRealizada> &series,
                     const QString &rutinaId = QStringLiteral("routine-push"),
                     const QString &rutinaNombre = QStringLiteral("Push A"))
{
    Entrenamiento entrenamiento(0, rutinaId, rutinaNombre, fecha);
    for (const SerieRealizada &item : series) {
        entrenamiento.addSerie(item);
    }
    return entrenamiento;
}

QPushButton *findButton(QWidget *parent, const QString &texto)
{
    for (QPushButton *boton : parent->findChildren<QPushButton *>()) {
        if (boton->text() == texto) {
            return boton;
        }
    }
    return nullptr;
}

QPushButton *findActionButton(QWidget *contenedor, const QString &prefijo)
{
    for (QPushButton *boton : contenedor->findChildren<QPushButton *>()) {
        if (boton->toolTip().startsWith(prefijo)) {
            return boton;
        }
    }
    return nullptr;
}

void acceptNextMessageBox()
{
    QTimer::singleShot(0, []() {
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *mensaje = qobject_cast<QMessageBox *>(widget)) {
                if (QAbstractButton *boton = mensaje->button(QMessageBox::Yes)) {
                    boton->click();
                } else {
                    mensaje->accept();
                }
                return;
            }
        }
    });
}

QStringList lineasCsv(const QString &ruta)
{
    QFile archivo(ruta);
    if (!archivo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    QTextStream stream(&archivo);
    stream.setEncoding(QStringConverter::Utf8);
    QStringList resultado;
    while (!stream.atEnd()) {
        const QString linea = stream.readLine();
        if (!linea.isEmpty()) {
            resultado.append(linea);
        }
    }
    return resultado;
}

} // namespace

class ProgresoV2Test : public QObject
{
    Q_OBJECT

private slots:
    // Filtros consistentes.
    void filtroPorFechaConsistente();
    void filtroPorEjercicioConsistente();
    void filtrosCombinados();
    void filtroInvalidoDetectado();
    void limpiarFiltrosInterfaz();

    // Evolución.
    void evolucionUnSoloEjercicio();
    void evolucionVariasSesiones();
    void evolucionVariosEjerciciosSinMezcla();
    void evolucionMismoDiaAgrupada();
    void evolucionSinRegistros();
    void pesosIgualesLineaHorizontal();

    // Historial y comparación.
    void detalleSesionMuestraSeriesYVolumen();
    void edicionYEliminacionDesdeHistorial();
    void recuperacionDesdeSqlite();
    void comparacionPrimeraSesion();
    void comparacionConSesionAnterior();
    void comparacionCargasIguales();
    void comparacionCambioRepeticiones();
    void comparacionEjerciciosDiferentes();

    // Registro rápido y sesión anterior.
    void agregarYEliminarSeriesInterfaz();
    void copiarSerieAnteriorInterfaz();
    void modificarValoresCopiados();
    void noGuardarAutomaticamente();
    void ultimaSesionRecuperada();
    void copiarSoloEjerciciosCompatibles();
    void valoresCopiadosEditables();

    // Estadísticas.
    void recordsMaximoFechaReps();
    void volumenSerieEjercicioSesionTotal();
    void volumenCargaCero();

    // CSV.
    void csvExportacionCorrecta();
    void csvCaracteresEspeciales();
    void csvSoloFiltrosActivos();
    void csvRutaInvalida();

    // SQLite y regresión.
    void sqliteConexionCorrecta();
    void sqliteErrorConexion();
    void consultaSinRegistrosNoEsError();
    void consultaFallidaDistintaDeVacia();
    void rollbackAlFallarInsercionSerie();
    void persistenciaTrasReiniciar();
    void interfazProgresoCompleta();
    void regresionCatalogoYRutinas();
};

void ProgresoV2Test::filtroPorFechaConsistente()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 20), {serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 80)})));

    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 10);
    filtros.hasta = QDate(2026, 11, 15);
    QCOMPARE(gestor.entrenamientos(filtros).size(), 1);
    QCOMPARE(gestor.historial(filtros).size(), 1);
    QCOMPARE(gestor.estadisticas(filtros).totalEntrenamientos, 1);
    QCOMPARE(gestor.evolucionTodos(filtros).size(), 1);
    QCOMPARE(gestor.evolucion(QStringLiteral("1"), filtros).first().pesoMaxKg, 70.0);
}

void ProgresoV2Test::filtroPorEjercicioConsistente()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70.0),
        serie(QStringLiteral("2"), QStringLiteral("Remo"), 1, 10, 80.0)})));

    FiltrosProgreso filtros;
    filtros.ejercicioId = QStringLiteral("1");
    const QVector<FilaHistorial> historial = gestor.historial(filtros);
    QCOMPARE(historial.size(), 1);
    QCOMPARE(historial.first().numeroSeries, 1);
    QCOMPARE(historial.first().pesoMaxKg, 70.0);
    QVERIFY(historial.first().filtradoPorEjercicio);
    QCOMPARE(historial.first().ejercicioFiltradoNombre, QStringLiteral("Press"));

    const QVector<PuntoEvolucion> puntos = gestor.evolucion(filtros.ejercicioId, filtros);
    QCOMPARE(puntos.size(), 1);
    QCOMPARE(puntos.first().ejercicioId, QStringLiteral("1"));
    QCOMPARE(gestor.pesoMaximo(QStringLiteral("1")), 70.0);
    QCOMPARE(gestor.estadisticas().maximos.size(), 2);
}

void ProgresoV2Test::filtrosCombinados()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 1), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 50)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 90)})));

    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 10);
    filtros.hasta = QDate(2026, 11, 30);
    filtros.ejercicioId = QStringLiteral("1");
    QCOMPARE(gestor.entrenamientos(filtros).size(), 1);
    QCOMPARE(gestor.historial(filtros).size(), 1);
    QCOMPARE(gestor.evolucionTodos(filtros).size(), 1);
    QCOMPARE(gestor.estadisticas(filtros).totalEntrenamientos, 1);
}

void ProgresoV2Test::filtroInvalidoDetectado()
{
    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 30);
    filtros.hasta = QDate(2026, 11, 1);
    QString error;
    QVERIFY(!filtros.esValido(&error));
    QVERIFY(error.contains(QStringLiteral("fecha inicial")));
}

void ProgresoV2Test::limpiarFiltrosInterfaz()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 20), {serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 80)})));

    GymSession session;
    ProgresoWidget widget(&session, &gestor);
    const QList<QTableWidget *> tablas = widget.findChildren<QTableWidget *>();
    QCOMPARE(tablas.size(), 2);
    QCOMPARE(tablas.first()->rowCount(), 2);
    QCOMPARE(tablas.at(1)->rowCount(), 2);

    const QList<QComboBox *> combos = widget.findChildren<QComboBox *>();
    const int indice = combos.first()->findData(QStringLiteral("1"));
    QVERIFY(indice >= 0);
    combos.first()->setCurrentIndex(indice);
    const QList<QDateEdit *> fechas = widget.findChildren<QDateEdit *>();
    fechas.at(0)->setDate(QDate(2026, 11, 1));
    fechas.at(1)->setDate(QDate(2026, 11, 10));
    QPushButton *aplicar = findButton(&widget, QStringLiteral("Aplicar filtros"));
    QVERIFY(aplicar);
    aplicar->click();
    QCOMPARE(tablas.first()->rowCount(), 1);
    QCOMPARE(tablas.at(1)->rowCount(), 1);

    QPushButton *limpiar = findButton(&widget, QStringLiteral("Limpiar filtros"));
    QVERIFY(limpiar);
    limpiar->click();
    QCOMPARE(tablas.first()->rowCount(), 2);
    QCOMPARE(tablas.at(1)->rowCount(), 2);
}

void ProgresoV2Test::evolucionUnSoloEjercicio()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    const QVector<PuntoEvolucion> puntos = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(puntos.size(), 1);
    QCOMPARE(puntos.first().pesoMaxKg, 60.0);
}

void ProgresoV2Test::evolucionVariasSesiones()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    const QVector<double> pesos{60.0, 65.0, 70.0, 75.0};
    const QVector<int> dias{5, 12, 19, 26};
    for (int i = 0; i < pesos.size(); ++i) {
        QVERIFY(gestor.registrar(sesion(QDate(2026, 11, dias.at(i)),
                                        {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, pesos.at(i))})));
    }
    const QVector<PuntoEvolucion> puntos = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(puntos.size(), 4);
    for (int i = 0; i < puntos.size(); ++i) {
        QCOMPARE(puntos.at(i).pesoMaxKg, pesos.at(i));
        QVERIFY(i == 0 || puntos.at(i - 1).fecha < puntos.at(i).fecha);
    }
}

void ProgresoV2Test::evolucionVariosEjerciciosSinMezcla()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60),
        serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 100)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {
        serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70),
        serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 110)})));

    const QVector<PuntoEvolucion> press = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(press.size(), 2);
    for (const PuntoEvolucion &punto : press) {
        QCOMPARE(punto.ejercicioId, QStringLiteral("1"));
        QVERIFY(punto.pesoMaxKg < 80.0);
    }
    QCOMPARE(gestor.evolucionTodos().size(), 4);
    QCOMPARE(gestor.estadisticas().maximos.size(), 2);
}

void ProgresoV2Test::evolucionMismoDiaAgrupada()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 8, 70)})));
    const QVector<PuntoEvolucion> puntos = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(puntos.size(), 1);
    QCOMPARE(puntos.first().pesoMaxKg, 70.0);
}

void ProgresoV2Test::evolucionSinRegistros()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.evolucionTodos().isEmpty());
    QVERIFY(gestor.estadisticas().maximos.isEmpty());
}

void ProgresoV2Test::pesosIgualesLineaHorizontal()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    for (int dia : {5, 12, 19}) {
        QVERIFY(gestor.registrar(sesion(QDate(2026, 11, dia),
                                        {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 65)})));
    }
    const QVector<PuntoEvolucion> puntos = gestor.evolucion(QStringLiteral("1"));
    QCOMPARE(puntos.size(), 3);
    for (const PuntoEvolucion &punto : puntos) {
        QCOMPARE(punto.pesoMaxKg, 65.0);
    }
}

void ProgresoV2Test::detalleSesionMuestraSeriesYVolumen()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60),
        serie(QStringLiteral("1"), QStringLiteral("Press"), 2, 8, 70),
        serie(QStringLiteral("2"), QStringLiteral("Remo"), 1, 12, 10)})));

    GymSession session;
    ProgresoWidget widget(&session, &gestor);
    QTableWidget *historial = widget.findChildren<QTableWidget *>().first();
    QWidget *acciones = historial->cellWidget(0, 6);
    QVERIFY(acciones);
    QPushButton *detalle = findActionButton(acciones, QStringLiteral("Ver detalles"));
    QVERIFY(detalle);

    SessionDetailDialog *dialog = nullptr;
    int filas = 0;
    QString volumen;
    QTimer::singleShot(0, [&]() {
        for (QWidget *ventana : QApplication::topLevelWidgets()) {
            if (auto *candidato = qobject_cast<SessionDetailDialog *>(ventana)) {
                dialog = candidato;
                if (QTableWidget *tabla = candidato->findChild<QTableWidget *>(QStringLiteral("detailTable"))) {
                    filas = tabla->rowCount();
                }
                for (QLabel *etiqueta : candidato->findChildren<QLabel *>()) {
                    if (etiqueta->text().contains(QStringLiteral("Volumen"))) {
                        volumen = etiqueta->text();
                    }
                }
                candidato->accept();
                return;
            }
        }
    });
    detalle->click();
    QVERIFY(dialog);
    QCOMPARE(filas, 3);
    QVERIFY(volumen.contains(QStringLiteral("1280.0")));
    QCOMPARE(gestor.entrenamientos().size(), 1);
}

void ProgresoV2Test::edicionYEliminacionDesdeHistorial()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    GymSession session;
    ProgresoWidget widget(&session, &gestor);
    QTableWidget *historial = widget.findChildren<QTableWidget *>().first();
    QWidget *acciones = historial->cellWidget(0, 6);
    QVERIFY(findActionButton(acciones, QStringLiteral("Editar")));
    QVERIFY(findActionButton(acciones, QStringLiteral("Eliminar")));
    acceptNextMessageBox();
    findActionButton(acciones, QStringLiteral("Eliminar"))->click();
    QVERIFY(gestor.entrenamientos().isEmpty());
}

void ProgresoV2Test::recuperacionDesdeSqlite()
{
    QTemporaryDir dir;
    const QString ruta = dir.filePath(QStringLiteral("f.sqlite"));
    {
        GestorProgreso gestor(ruta, uniqueConnection(QStringLiteral("v2_")));
        QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    }
    GestorProgreso reabierto(ruta, uniqueConnection(QStringLiteral("v2_")));
    QCOMPARE(reabierto.entrenamientos().size(), 1);
    QCOMPARE(reabierto.entrenamientos().first().series().size(), 1);
}

void ProgresoV2Test::comparacionPrimeraSesion()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    const int id = gestor.entrenamientos().first().id();
    const QVector<ComparacionEjercicio> comparaciones = gestor.compararSesionAnterior(id);
    QCOMPARE(comparaciones.size(), 1);
    QVERIFY(!comparaciones.first().tieneSesionAnterior);
    QCOMPARE(comparaciones.first().pesoActualKg, 60.0);
}

void ProgresoV2Test::comparacionConSesionAnterior()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 65)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    const int id = gestor.entrenamientos().first().id();
    const ComparacionEjercicio comparacion = gestor.compararSesionAnterior(id).first();
    QVERIFY(comparacion.tieneSesionAnterior);
    QCOMPARE(comparacion.pesoAnteriorKg, 65.0);
    QCOMPARE(comparacion.pesoActualKg, 70.0);
    QCOMPARE(comparacion.diferenciaKg, 5.0);
    QCOMPARE(comparacion.repeticionesAnterior, 10);
}

void ProgresoV2Test::comparacionCargasIguales()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    const int id = gestor.entrenamientos().first().id();
    QCOMPARE(gestor.compararSesionAnterior(id).first().diferenciaKg, 0.0);
}

void ProgresoV2Test::comparacionCambioRepeticiones()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 75)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 5, 80)})));
    const int id = gestor.entrenamientos().first().id();
    const ComparacionEjercicio comparacion = gestor.compararSesionAnterior(id).first();
    QCOMPARE(comparacion.diferenciaKg, 5.0);
    QCOMPARE(comparacion.repeticionesAnterior, 10);
    QCOMPARE(comparacion.repeticionesActual, 5);
}

void ProgresoV2Test::comparacionEjerciciosDiferentes()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 100)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    const int id = gestor.entrenamientos().first().id();
    const ComparacionEjercicio comparacion = gestor.compararSesionAnterior(id).first();
    QVERIFY(comparacion.tieneSesionAnterior);
    QCOMPARE(comparacion.ejercicioId, QStringLiteral("1"));
    QCOMPARE(comparacion.pesoAnteriorKg, 0.0);
}

void ProgresoV2Test::agregarYEliminarSeriesInterfaz()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    QDoubleSpinBox *peso = dialog.findChildren<QDoubleSpinBox *>().first();
    peso->setValue(60.0);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();
    peso->setValue(65.0);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();
    QTableWidget *tabla = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QCOMPARE(tabla->rowCount(), 2);
    findActionButton(tabla, QStringLiteral("Quitar serie"))->click();
    QCOMPARE(tabla->rowCount(), 1);
    QVERIFY(gestor.entrenamientos().isEmpty());
}

void ProgresoV2Test::copiarSerieAnteriorInterfaz()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    QDoubleSpinBox *peso = dialog.findChildren<QDoubleSpinBox *>().first();
    peso->setValue(60.0);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();

    const QList<QSpinBox *> spins = dialog.findChildren<QSpinBox *>();
    QCOMPARE(spins.at(0)->value(), 2);
    spins.at(1)->setValue(12);
    peso->setValue(99.0);
    findButton(&dialog, QStringLiteral("Copiar serie anterior"))->click();
    QCOMPARE(spins.at(1)->value(), 10);
    QCOMPARE(peso->value(), 60.0);
    QVERIFY(gestor.entrenamientos().isEmpty());
}

void ProgresoV2Test::modificarValoresCopiados()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    QDoubleSpinBox *peso = dialog.findChildren<QDoubleSpinBox *>().first();
    peso->setValue(60.0);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();
    findButton(&dialog, QStringLiteral("Copiar serie anterior"))->click();
    peso->setValue(70.0);
    findButton(&dialog, QStringLiteral("Agregar serie"))->click();
    QTableWidget *tabla = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QCOMPARE(tabla->rowCount(), 2);
    QCOMPARE(tabla->item(1, 3)->text(), QStringLiteral("70.0 kg"));
}

void ProgresoV2Test::noGuardarAutomaticamente()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    acceptNextMessageBox();
    findButton(&dialog, QStringLiteral("Usar último entrenamiento como referencia"))->click();
    QCOMPARE(gestor.entrenamientos().size(), 1);
    QTableWidget *tabla = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QCOMPARE(tabla->rowCount(), 1);
}

void ProgresoV2Test::ultimaSesionRecuperada()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 12), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 70)})));
    const QVector<Entrenamiento> ultima = gestor.ultimaSesionPorRutina(QStringLiteral("routine-push"));
    QCOMPARE(ultima.size(), 1);
    QCOMPARE(ultima.first().fecha(), QDate(2026, 11, 12));
    QCOMPARE(ultima.first().series().first().pesoKg(), 70.0);
}

void ProgresoV2Test::copiarSoloEjerciciosCompatibles()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    GymSession session;
    const Routine *push = session.findRoutine(QStringLiteral("routine-push"));
    QVERIFY(push && push->exercises.size() >= 2);
    const QString idCompatible = push->exercises.at(0).exerciseId;
    const QString idEliminado = QStringLiteral("ejercicio-eliminado");
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(idCompatible, QStringLiteral("Compatible"), 1, 10, 60),
        serie(idEliminado, QStringLiteral("Eliminado"), 1, 8, 50)})));

    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    acceptNextMessageBox();
    findButton(&dialog, QStringLiteral("Usar último entrenamiento como referencia"))->click();
    QTableWidget *tabla = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QCOMPARE(tabla->rowCount(), 1);
    QCOMPARE(tabla->item(0, 0)->text().contains(QStringLiteral("Eliminado")), false);
}

void ProgresoV2Test::valoresCopiadosEditables()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    GymSession session;
    WorkoutDialog dialog(&session, &gestor);
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    combos.first()->setCurrentIndex(combos.first()->findData(QStringLiteral("routine-push")));
    acceptNextMessageBox();
    findButton(&dialog, QStringLiteral("Usar último entrenamiento como referencia"))->click();

    QTableWidget *tabla = dialog.findChild<QTableWidget *>(QStringLiteral("seriesTable"));
    QVERIFY(tabla && tabla->rowCount() == 1);
    emit tabla->cellClicked(0, 0);
    QDoubleSpinBox *peso = dialog.findChildren<QDoubleSpinBox *>().first();
    peso->setValue(75.0);
    findButton(&dialog, QStringLiteral("Actualizar serie"))->click();
    acceptNextMessageBox();
    findButton(&dialog, QStringLiteral("Guardar entrenamiento"))->click();
    QCOMPARE(gestor.entrenamientos().size(), 2);
    QCOMPARE(gestor.entrenamientos().first().series().first().pesoKg(), 75.0);
}

void ProgresoV2Test::recordsMaximoFechaReps()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 20), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 5, 100)})));
    const EstadisticasProgreso stats = gestor.estadisticas();
    QCOMPARE(stats.maximos.size(), 1);
    QCOMPARE(stats.maximos.first().pesoMaxKg, 100.0);
    QCOMPARE(stats.maximos.first().repeticiones, 5);
    QCOMPARE(stats.maximos.first().fecha, QDate(2026, 11, 20));
}

void ProgresoV2Test::volumenSerieEjercicioSesionTotal()
{
    const SerieRealizada s1 = serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60);
    const SerieRealizada s2 = serie(QStringLiteral("1"), QStringLiteral("Press"), 2, 10, 65);
    const SerieRealizada s3 = serie(QStringLiteral("1"), QStringLiteral("Press"), 3, 8, 70);
    QCOMPARE(calculos::volumenSerie(s1), 600.0);
    QCOMPARE(calculos::volumenSerie(s2), 650.0);
    QCOMPARE(calculos::volumenSerie(s3), 560.0);

    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {s1, s2, s3})));
    const Entrenamiento guardada = gestor.entrenamientos().first();
    QCOMPARE(calculos::volumenEntrenamiento(guardada), 1810.0);
    QCOMPARE(gestor.estadisticas().volumenTotalKg, 1810.0);
    QCOMPARE(gestor.estadisticas().maximos.first().volumenKg, 1810.0);
}

void ProgresoV2Test::volumenCargaCero()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(QStringLiteral("4"), QStringLiteral("Dominadas"), 1, 10, 0.0)})));
    QCOMPARE(calculos::volumenEntrenamiento(gestor.entrenamientos().first()), 0.0);
    QCOMPARE(gestor.estadisticas().volumenTotalKg, 0.0);
}

void ProgresoV2Test::csvExportacionCorrecta()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {
        serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    const QString csv = dir.filePath(QStringLiteral("historial.csv"));
    QString error;
    QVERIFY(gestor.exportarHistorialCsv(csv, FiltrosProgreso(), &error));
    QVERIFY(error.isEmpty());
    const QStringList lineas = lineasCsv(csv);
    QCOMPARE(lineas.size(), 2);
    QVERIFY(lineas.first().startsWith(QStringLiteral("Fecha,Rutina,Ejercicio")));
    QVERIFY(lineas.at(1).contains(QStringLiteral("2026-11-05")));
    QVERIFY(lineas.at(1).endsWith(QStringLiteral("600.00")));
}

void ProgresoV2Test::csvCaracteresEspeciales()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5),
                                    {serie(QStringLiteral("1"),
                                           QStringLiteral("Press, \"banca\""), 1, 10, 60)},
                                    QStringLiteral("routine-custom"),
                                    QStringLiteral("Push \"A\", especial"))));
    const QString csv = dir.filePath(QStringLiteral("historial.csv"));
    QVERIFY(gestor.exportarHistorialCsv(csv));
    const QStringList lineas = lineasCsv(csv);
    QCOMPARE(lineas.size(), 2);
    QVERIFY(lineas.at(1).contains(QStringLiteral("\"Push \"\"A\"\", especial\"")));
    QVERIFY(lineas.at(1).contains(QStringLiteral("\"Press, \"\"banca\"\"\"")));
}

void ProgresoV2Test::csvSoloFiltrosActivos()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 20), {serie(QStringLiteral("3"), QStringLiteral("Sentadilla"), 1, 8, 90)})));
    FiltrosProgreso filtros;
    filtros.desde = QDate(2026, 11, 15);
    filtros.ejercicioId = QStringLiteral("3");
    const QString csv = dir.filePath(QStringLiteral("filtrado.csv"));
    QVERIFY(gestor.exportarHistorialCsv(csv, filtros));
    const QStringList lineas = lineasCsv(csv);
    QCOMPARE(lineas.size(), 2);
    QVERIFY(lineas.at(1).contains(QStringLiteral("Sentadilla")));
    QVERIFY(!lineas.at(1).contains(QStringLiteral("Press")));
}

void ProgresoV2Test::csvRutaInvalida()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QString error;
    const QString ruta = dir.filePath(QStringLiteral("no-existe")) + QStringLiteral("/salida.csv");
    QVERIFY(!gestor.exportarHistorialCsv(ruta, FiltrosProgreso(), &error));
    QVERIFY(!error.isEmpty());
}

void ProgresoV2Test::sqliteConexionCorrecta()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.isReady());
    QVERIFY(gestor.lastError().isEmpty());
}

void ProgresoV2Test::sqliteErrorConexion()
{
    QTemporaryDir dir;
    const QString archivo = dir.filePath(QStringLiteral("archivo.txt"));
    QFile f(archivo);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
    f.close();
    GestorProgreso gestor(archivo + QStringLiteral("/hijo.sqlite"),
                          uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(!gestor.isReady());
    QVERIFY(!gestor.lastError().isEmpty());
    QString error;
    QVERIFY(gestor.entrenamientos(FiltrosProgreso(), &error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void ProgresoV2Test::consultaSinRegistrosNoEsError()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    QString error;
    QVERIFY(gestor.entrenamientos(FiltrosProgreso(), &error).isEmpty());
    QVERIFY(error.isEmpty());
    QVERIFY(gestor.lastError().isEmpty());
}

void ProgresoV2Test::consultaFallidaDistintaDeVacia()
{
    QTemporaryDir dir;
    const QString ruta = dir.filePath(QStringLiteral("f.sqlite"));
    GestorProgreso gestor(ruta, uniqueConnection(QStringLiteral("v2_")));
    QVERIFY(gestor.isReady());

    database::DatabaseManager otro(ruta, uniqueConnection(QStringLiteral("otra_")));
    QVERIFY(otro.open());
    QSqlQuery query(otro.database());
    QVERIFY(query.exec(QStringLiteral("DROP TABLE entrenamientos")));

    QString error;
    const QVector<Entrenamiento> resultado = gestor.entrenamientos(FiltrosProgreso(), &error);
    QVERIFY(resultado.isEmpty());
    QVERIFY(!error.isEmpty());
    QVERIFY(!gestor.lastError().isEmpty());
}

void ProgresoV2Test::rollbackAlFallarInsercionSerie()
{
    QTemporaryDir dir;
    const QString ruta = dir.filePath(QStringLiteral("f.sqlite"));
    GestorProgreso gestor(ruta, uniqueConnection(QStringLiteral("v2_")));

    database::DatabaseManager otro(ruta, uniqueConnection(QStringLiteral("otra_")));
    QVERIFY(otro.open());
    QSqlQuery trigger(otro.database());
    QVERIFY(trigger.exec(QStringLiteral(
        "CREATE TRIGGER falla_serie BEFORE INSERT ON series_realizadas "
        "BEGIN SELECT RAISE(ABORT, 'fallo controlado'); END")));

    QString error;
    QVERIFY(!gestor.registrar(sesion(QDate(2026, 11, 5),
                                     {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)}),
                              &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(gestor.entrenamientos().isEmpty());

    QSqlQuery drop(otro.database());
    QVERIFY(drop.exec(QStringLiteral("DROP TRIGGER falla_serie")));
}

void ProgresoV2Test::persistenciaTrasReiniciar()
{
    QTemporaryDir dir;
    const QString ruta = dir.filePath(QStringLiteral("f.sqlite"));
    {
        GestorProgreso gestor(ruta, uniqueConnection(QStringLiteral("v2_")));
        QVERIFY(gestor.registrar(sesion(QDate(2026, 11, 5), {serie(QStringLiteral("1"), QStringLiteral("Press"), 1, 10, 60)})));
    }
    GestorProgreso gestor(ruta, uniqueConnection(QStringLiteral("v2_")));
    QCOMPARE(gestor.entrenamientos().size(), 1);
    QCOMPARE(gestor.estadisticas().totalEntrenamientos, 1);
}

void ProgresoV2Test::interfazProgresoCompleta()
{
    QTemporaryDir dir;
    GestorProgreso gestor(dir.filePath(QStringLiteral("f.sqlite")), uniqueConnection(QStringLiteral("v2_")));
    GymSession session;
    ProgresoWidget widget(&session, &gestor);
    QCOMPARE(widget.findChildren<QTableWidget *>().size(), 2);
    QCOMPARE(widget.findChildren<StatCard *>().size(), 3);
    QVERIFY(widget.findChild<LineChartWidget *>());
    QVERIFY(findButton(&widget, QStringLiteral("Exportar historial")));

    bool estadoVisible = false;
    for (QLabel *label : widget.findChildren<QLabel *>()) {
        if (label->text().contains(QStringLiteral("SQLite conectado"))) {
            estadoVisible = true;
        }
    }
    QVERIFY(estadoVisible);
}

void ProgresoV2Test::regresionCatalogoYRutinas()
{
    QVERIFY(!ExerciseCatalog::all().isEmpty());
    GymSession session;
    QVERIFY(session.routineCount() >= 4);
    QVERIFY(session.findRoutine(QStringLiteral("routine-push")));

    QSettings settings;
    tutorial::markCompleted(settings, true);
    MainWindow ventana;
    QVERIFY(ventana.findChild<ProgresoWidget *>());
}

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("GymTrackTests"));
    QCoreApplication::setApplicationName(QStringLiteral("GymTrackTests"));
    QApplication app(argc, argv);
    ProgresoV2Test test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_progreso_v2.moc"
