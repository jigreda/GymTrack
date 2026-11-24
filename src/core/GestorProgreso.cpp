#include "GestorProgreso.h"

#include "HistorialCsvExporter.h"
#include "ProgresoCalculos.h"

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QtGlobal>

#include <algorithm>

namespace gymtrack {
namespace core {

namespace {

struct MaximoSerie {
    double peso = 0.0;
    int repeticiones = 0;
};

MaximoSerie maximoParaEjercicio(const QVector<SerieRealizada> &series,
                                const QString &ejercicioId)
{
    MaximoSerie resultado;
    for (const SerieRealizada &serie : series) {
        if (serie.ejercicioId() != ejercicioId || serie.pesoKg() <= resultado.peso) {
            continue;
        }
        resultado.peso = serie.pesoKg();
        resultado.repeticiones = serie.repeticiones();
    }
    return resultado;
}

} // namespace

GestorProgreso::GestorProgreso(const QString &databasePath,
                               const QString &connectionName,
                               QObject *parent)
    : QObject(parent)
    , m_database(databasePath, connectionName)
    , m_repository(&m_database)
{
    QString error;
    if (!m_database.open(&error)) {
        m_lastError = error;
    }
}

bool GestorProgreso::fail(const QString &message, QString *error)
{
    m_lastError = message;
    if (error) {
        *error = message;
    }
    return false;
}

void GestorProgreso::setLastError(const QString &message) const
{
    m_lastError = message;
}

bool GestorProgreso::registrar(const Entrenamiento &entrenamiento, QString *error)
{
    QString validacion;
    if (!entrenamiento.isValid(&validacion)) {
        return fail(validacion, error);
    }

    int nuevoId = 0;
    if (!m_repository.crear(entrenamiento, &nuevoId, error)) {
        m_lastError = m_repository.lastError();
        return false;
    }

    m_lastError.clear();
    emit progresoChanged();
    return true;
}

bool GestorProgreso::actualizar(const Entrenamiento &entrenamiento, QString *error)
{
    if (entrenamiento.id() <= 0) {
        return fail(QStringLiteral("No se puede editar un entrenamiento sin identificador."), error);
    }
    QString validacion;
    if (!entrenamiento.isValid(&validacion)) {
        return fail(validacion, error);
    }
    QString existeError;
    if (!m_repository.existe(entrenamiento.id(), &existeError)) {
        const QString mensaje = existeError.isEmpty()
                ? QStringLiteral("No existe el entrenamiento que se intentó editar.")
                : existeError;
        return fail(mensaje, error);
    }

    if (!m_repository.actualizar(entrenamiento, error)) {
        m_lastError = m_repository.lastError();
        return false;
    }

    m_lastError.clear();
    emit progresoChanged();
    return true;
}

bool GestorProgreso::eliminar(int id, QString *error)
{
    QString existeError;
    if (id <= 0 || !m_repository.existe(id, &existeError)) {
        const QString mensaje = (id <= 0 || existeError.isEmpty())
                ? QStringLiteral("No existe el entrenamiento que se intentó eliminar.")
                : existeError;
        return fail(mensaje, error);
    }
    if (!m_repository.eliminar(id, error)) {
        m_lastError = m_repository.lastError();
        return false;
    }

    m_lastError.clear();
    emit progresoChanged();
    return true;
}

QVector<Entrenamiento> GestorProgreso::entrenamientos(const FiltrosProgreso &filtros,
                                                      QString *error) const
{
    const QVector<Entrenamiento> resultado = m_repository.listar(filtros, error);
    const QString errorRepository = m_repository.lastError();
    if (!errorRepository.isEmpty()) {
        setLastError(errorRepository);
        if (error) {
            *error = errorRepository;
        }
    } else {
        setLastError(QString());
        if (error) {
            error->clear();
        }
    }
    return resultado;
}

Entrenamiento GestorProgreso::buscarPorId(int id, QString *error) const
{
    for (const Entrenamiento &entrenamiento : entrenamientos(FiltrosProgreso(), error)) {
        if (entrenamiento.id() == id) {
            return entrenamiento;
        }
    }
    return Entrenamiento();
}

QVector<Entrenamiento> GestorProgreso::buscarPorFecha(const QDate &fecha) const
{
    FiltrosProgreso filtros;
    filtros.desde = fecha;
    filtros.hasta = fecha;
    return entrenamientos(filtros);
}

QVector<Entrenamiento> GestorProgreso::filtrarPorEjercicio(const QString &ejercicioId) const
{
    FiltrosProgreso filtros;
    filtros.ejercicioId = ejercicioId;
    return entrenamientos(filtros);
}

QVector<SerieRealizada> GestorProgreso::series(int entrenamientoId, QString *error) const
{
    const QVector<SerieRealizada> resultado = m_repository.seriesDe(entrenamientoId, error);
    const QString errorRepository = m_repository.lastError();
    if (!errorRepository.isEmpty()) {
        setLastError(errorRepository);
        if (error) {
            *error = errorRepository;
        }
    } else {
        setLastError(QString());
        if (error) {
            error->clear();
        }
    }
    return resultado;
}

QVector<FilaHistorial> GestorProgreso::historial(const FiltrosProgreso &filtros,
                                                 QString *error) const
{
    QVector<FilaHistorial> filas;
    for (const Entrenamiento &entrenamiento : entrenamientos(filtros, error)) {
        const bool filtrado = !filtros.ejercicioId.isEmpty();
        FilaHistorial fila;
        fila.entrenamientoId = entrenamiento.id();
        fila.fecha = entrenamiento.fecha();
        fila.rutinaNombre = entrenamiento.rutinaNombre();
        fila.filtradoPorEjercicio = filtrado;

        QStringList nombres;
        QSet<QString> vistos;
        int minimo = -1;
        int maximo = -1;
        for (const SerieRealizada &serie : entrenamiento.series()) {
            const bool coincide = !filtrado || serie.ejercicioId() == filtros.ejercicioId;
            const QString nombre = serie.ejercicioNombre().isEmpty()
                    ? serie.ejercicioId()
                    : serie.ejercicioNombre();
            if (coincide && !vistos.contains(serie.ejercicioId())) {
                vistos.insert(serie.ejercicioId());
                nombres.append(nombre);
                if (filtrado) {
                    fila.ejercicioFiltradoNombre = nombre;
                }
            }
            if (!coincide) {
                continue;
            }
            fila.numeroSeries++;
            fila.volumenKg += calculos::volumenSerie(serie);
            fila.pesoMaxKg = qMax(fila.pesoMaxKg, serie.pesoKg());
            minimo = minimo < 0 ? serie.repeticiones() : qMin(minimo, serie.repeticiones());
            maximo = maximo < 0 ? serie.repeticiones() : qMax(maximo, serie.repeticiones());
        }
        fila.ejercicios = nombres.join(QStringLiteral(", "));
        fila.repeticiones = minimo == maximo
                ? QString::number(minimo)
                : QStringLiteral("%1–%2").arg(minimo).arg(maximo);
        filas.append(fila);
    }
    return filas;
}

EstadisticasProgreso GestorProgreso::estadisticas(const FiltrosProgreso &filtros,
                                                  QString *error) const
{
    EstadisticasProgreso stats;
    const QVector<Entrenamiento> todas = entrenamientos(filtros, error);
    stats.totalEntrenamientos = todas.size();
    stats.volumenTotalKg = calculos::volumenTotal(todas);

    if (!todas.isEmpty()) {
        stats.ultimaRutina = todas.first().rutinaNombre();
        stats.ultimaFecha = todas.first().fecha();
    }

    QHash<QString, RegistroMaximo> maximos;
    for (const Entrenamiento &entrenamiento : todas) {
        for (const SerieRealizada &serie : entrenamiento.series()) {
            auto it = maximos.find(serie.ejercicioId());
            if (it == maximos.end()) {
                RegistroMaximo registro;
                registro.ejercicioId = serie.ejercicioId();
                registro.ejercicioNombre = serie.ejercicioNombre();
                registro.pesoMaxKg = serie.pesoKg();
                registro.repeticiones = serie.repeticiones();
                registro.volumenKg = calculos::volumenSerie(serie);
                registro.fecha = entrenamiento.fecha();
                maximos.insert(serie.ejercicioId(), registro);
            } else {
                it->volumenKg += calculos::volumenSerie(serie);
                if (serie.pesoKg() > it->pesoMaxKg) {
                    it->pesoMaxKg = serie.pesoKg();
                    it->repeticiones = serie.repeticiones();
                    it->fecha = entrenamiento.fecha();
                    if (!serie.ejercicioNombre().isEmpty()) {
                        it->ejercicioNombre = serie.ejercicioNombre();
                    }
                }
            }
        }
    }

    for (auto it = maximos.constBegin(); it != maximos.constEnd(); ++it) {
        stats.maximos.append(it.value());
    }
    std::sort(stats.maximos.begin(), stats.maximos.end(),
              [](const RegistroMaximo &a, const RegistroMaximo &b) {
                  return a.ejercicioNombre < b.ejercicioNombre;
              });
    return stats;
}

double GestorProgreso::pesoMaximo(const QString &ejercicioId,
                                  const FiltrosProgreso &filtros) const
{
    if (ejercicioId.isEmpty()) {
        return 0.0;
    }
    FiltrosProgreso aplicados = filtros;
    aplicados.ejercicioId = ejercicioId;
    for (const RegistroMaximo &registro : estadisticas(aplicados).maximos) {
        if (registro.ejercicioId == ejercicioId) {
            return registro.pesoMaxKg;
        }
    }
    return 0.0;
}

QVector<PuntoEvolucion> GestorProgreso::evolucion(const QString &ejercicioId,
                                                  const FiltrosProgreso &filtros) const
{
    FiltrosProgreso aplicados = filtros;
    aplicados.ejercicioId = ejercicioId;
    return evolucionTodosSegun(aplicados);
}

QVector<PuntoEvolucion> GestorProgreso::evolucionTodos(const FiltrosProgreso &filtros) const
{
    return evolucionTodosSegun(filtros);
}

QVector<PuntoEvolucion> GestorProgreso::evolucionTodosSegun(
        const FiltrosProgreso &filtros) const
{
    QVector<PuntoEvolucion> puntos;
    for (const Entrenamiento &entrenamiento : entrenamientos(filtros)) {
        QHash<QString, PuntoEvolucion> porEjercicio;
        for (const SerieRealizada &serie : entrenamiento.series()) {
            if (!filtros.ejercicioId.isEmpty()
                && serie.ejercicioId() != filtros.ejercicioId) {
                continue;
            }
            const QString nombre = serie.ejercicioNombre().isEmpty()
                    ? serie.ejercicioId()
                    : serie.ejercicioNombre();
            auto it = porEjercicio.find(serie.ejercicioId());
            if (it == porEjercicio.end()) {
                PuntoEvolucion punto;
                punto.fecha = entrenamiento.fecha();
                punto.ejercicioId = serie.ejercicioId();
                punto.ejercicioNombre = nombre;
                punto.pesoMaxKg = serie.pesoKg();
                porEjercicio.insert(serie.ejercicioId(), punto);
            } else if (serie.pesoKg() > it->pesoMaxKg) {
                it->pesoMaxKg = serie.pesoKg();
                it->ejercicioNombre = nombre;
            }
        }
        for (auto it = porEjercicio.constBegin(); it != porEjercicio.constEnd(); ++it) {
            puntos.append(it.value());
        }
    }
    return calculos::agruparEvolucionDiaria(puntos);
}

QVector<ComparacionEjercicio> GestorProgreso::compararSesionAnterior(int entrenamientoId) const
{
    QVector<ComparacionEjercicio> resultado;
    const QVector<Entrenamiento> todas = entrenamientos();

    int indiceActual = -1;
    for (int i = 0; i < todas.size(); ++i) {
        if (todas.at(i).id() == entrenamientoId) {
            indiceActual = i;
            break;
        }
    }
    if (indiceActual < 0) {
        return resultado;
    }

    const Entrenamiento &actual = todas.at(indiceActual);
    const bool hayAnterior = indiceActual + 1 < todas.size();
    const Entrenamiento *anterior = hayAnterior ? &todas.at(indiceActual + 1) : nullptr;

    QSet<QString> vistos;
    for (const SerieRealizada &serie : actual.series()) {
        if (vistos.contains(serie.ejercicioId())) {
            continue;
        }
        vistos.insert(serie.ejercicioId());

        const MaximoSerie maxActual = maximoParaEjercicio(actual.series(), serie.ejercicioId());
        const MaximoSerie maxAnterior = anterior
                ? maximoParaEjercicio(anterior->series(), serie.ejercicioId())
                : MaximoSerie();

        ComparacionEjercicio comparacion;
        comparacion.ejercicioId = serie.ejercicioId();
        comparacion.ejercicioNombre = serie.ejercicioNombre().isEmpty()
                ? serie.ejercicioId()
                : serie.ejercicioNombre();
        comparacion.tieneSesionAnterior = hayAnterior;
        comparacion.fechaActual = actual.fecha();
        comparacion.pesoActualKg = maxActual.peso;
        comparacion.repeticionesActual = maxActual.repeticiones;
        if (anterior) {
            comparacion.fechaAnterior = anterior->fecha();
            comparacion.pesoAnteriorKg = maxAnterior.peso;
            comparacion.repeticionesAnterior = maxAnterior.repeticiones;
            comparacion.diferenciaKg = maxActual.peso - maxAnterior.peso;
        }
        resultado.append(comparacion);
    }

    std::sort(resultado.begin(), resultado.end(),
              [](const ComparacionEjercicio &a, const ComparacionEjercicio &b) {
                  return a.ejercicioNombre < b.ejercicioNombre;
              });
    return resultado;
}

QVector<Entrenamiento> GestorProgreso::ultimaSesionPorRutina(const QString &rutinaId,
                                                             QString *error) const
{
    if (rutinaId.isEmpty()) {
        return {};
    }
    FiltrosProgreso filtros;
    filtros.rutinaId = rutinaId;
    const QVector<Entrenamiento> sesiones = entrenamientos(filtros, error);
    return sesiones.isEmpty() ? QVector<Entrenamiento>() : QVector<Entrenamiento>{sesiones.first()};
}

bool GestorProgreso::exportarHistorialCsv(const QString &ruta,
                                          const FiltrosProgreso &filtros,
                                          QString *error) const
{
    QString consultaError;
    const QVector<Entrenamiento> sesiones = entrenamientos(filtros, &consultaError);
    if (!consultaError.isEmpty()) {
        setLastError(consultaError);
        if (error) {
            *error = consultaError;
        }
        return false;
    }

    HistorialCsvExporter exporter;
    if (!exporter.exportar(ruta, sesiones, error)) {
        setLastError(error && !error->isEmpty()
                         ? *error
                         : QStringLiteral("No se pudo exportar el historial."));
        return false;
    }
    setLastError(QString());
    return true;
}

} // namespace core
} // namespace gymtrack
