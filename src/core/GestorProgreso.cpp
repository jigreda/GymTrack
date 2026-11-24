#include "GestorProgreso.h"

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QtGlobal>

#include <algorithm>

namespace gymtrack {
namespace core {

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
    if (!m_repository.existe(entrenamiento.id())) {
        return fail(QStringLiteral("No existe el entrenamiento que se intentó editar."), error);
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
    if (id <= 0 || !m_repository.existe(id)) {
        return fail(QStringLiteral("No existe el entrenamiento que se intentó eliminar."), error);
    }
    if (!m_repository.eliminar(id, error)) {
        m_lastError = m_repository.lastError();
        return false;
    }

    m_lastError.clear();
    emit progresoChanged();
    return true;
}

QVector<Entrenamiento> GestorProgreso::entrenamientos(const FiltrosProgreso &filtros) const
{
    return m_repository.listar(filtros);
}

Entrenamiento GestorProgreso::buscarPorId(int id) const
{
    for (const Entrenamiento &entrenamiento : entrenamientos()) {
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

QVector<SerieRealizada> GestorProgreso::series(int entrenamientoId) const
{
    return m_repository.seriesDe(entrenamientoId);
}

QVector<FilaHistorial> GestorProgreso::historial(const FiltrosProgreso &filtros) const
{
    QVector<FilaHistorial> filas;
    for (const Entrenamiento &entrenamiento : entrenamientos(filtros)) {
        FilaHistorial fila;
        fila.entrenamientoId = entrenamiento.id();
        fila.fecha = entrenamiento.fecha();
        fila.rutinaNombre = entrenamiento.rutinaNombre();
        fila.numeroSeries = entrenamiento.series().size();

        QStringList nombres;
        QSet<QString> vistos;
        int minimo = -1;
        int maximo = -1;
        for (const SerieRealizada &serie : entrenamiento.series()) {
            if (!vistos.contains(serie.ejercicioId())) {
                vistos.insert(serie.ejercicioId());
                nombres.append(serie.ejercicioNombre().isEmpty()
                                   ? serie.ejercicioId()
                                   : serie.ejercicioNombre());
            }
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

EstadisticasProgreso GestorProgreso::estadisticas() const
{
    EstadisticasProgreso stats;
    const QVector<Entrenamiento> todas = entrenamientos();
    stats.totalEntrenamientos = todas.size();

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
                registro.fecha = entrenamiento.fecha();
                maximos.insert(serie.ejercicioId(), registro);
            } else if (serie.pesoKg() > it->pesoMaxKg) {
                it->pesoMaxKg = serie.pesoKg();
                it->fecha = entrenamiento.fecha();
                if (!serie.ejercicioNombre().isEmpty()) {
                    it->ejercicioNombre = serie.ejercicioNombre();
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

double GestorProgreso::pesoMaximo(const QString &ejercicioId) const
{
    double maximo = 0.0;
    for (const Entrenamiento &entrenamiento : filtrarPorEjercicio(ejercicioId)) {
        for (const SerieRealizada &serie : entrenamiento.series()) {
            if (serie.ejercicioId() == ejercicioId) {
                maximo = qMax(maximo, serie.pesoKg());
            }
        }
    }
    return maximo;
}

QVector<PuntoEvolucion> GestorProgreso::evolucion(const QString &ejercicioId) const
{
    FiltrosProgreso filtros;
    filtros.ejercicioId = ejercicioId;
    return evolucionTodosSegun(filtros);
}

QVector<PuntoEvolucion> GestorProgreso::evolucionTodos() const
{
    return evolucionTodosSegun(FiltrosProgreso());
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
                it->fecha = entrenamiento.fecha();
                it->ejercicioNombre = nombre;
            }
        }
        for (auto it = porEjercicio.constBegin(); it != porEjercicio.constEnd(); ++it) {
            puntos.append(it.value());
        }
    }

    std::sort(puntos.begin(), puntos.end(), [](const PuntoEvolucion &a, const PuntoEvolucion &b) {
        if (a.fecha != b.fecha) {
            return a.fecha < b.fecha;
        }
        if (a.ejercicioNombre != b.ejercicioNombre) {
            return a.ejercicioNombre < b.ejercicioNombre;
        }
        return a.ejercicioId < b.ejercicioId;
    });
    return puntos;
}

} // namespace core
} // namespace gymtrack
