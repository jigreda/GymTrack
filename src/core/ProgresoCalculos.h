#pragma once

#include "Entrenamiento.h"
#include "ProgresoModels.h"

#include <QHash>
#include <QString>
#include <QVector>

#include <algorithm>

namespace gymtrack {
namespace core {
namespace calculos {

/* Volumen de carga externa registrado en una serie: peso x repeticiones. */
inline double volumenSerie(const SerieRealizada &serie)
{
    return serie.pesoKg() * static_cast<double>(serie.repeticiones());
}

inline double volumenEntrenamiento(const Entrenamiento &entrenamiento)
{
    double total = 0.0;
    for (const SerieRealizada &serie : entrenamiento.series()) {
        total += volumenSerie(serie);
    }
    return total;
}

inline double volumenTotal(const QVector<Entrenamiento> &entrenamientos)
{
    double total = 0.0;
    for (const Entrenamiento &entrenamiento : entrenamientos) {
        total += volumenEntrenamiento(entrenamiento);
    }
    return total;
}

/* Peso máximo de un conjunto de series; opcionalmente devuelve sus repeticiones. */
inline double pesoMaximoConReps(const QVector<SerieRealizada> &series,
                                int *repeticiones = nullptr)
{
    double maximo = 0.0;
    int reps = 0;
    for (const SerieRealizada &serie : series) {
        if (serie.pesoKg() > maximo) {
            maximo = serie.pesoKg();
            reps = serie.repeticiones();
        }
    }
    if (repeticiones) {
        *repeticiones = reps;
    }
    return maximo;
}

/*
 * Agrupa las evoluciones por día y ejercicio. Si una misma fecha tiene varias
 * sesiones, se conserva el peso máximo para mantener una escala diaria coherente.
 */
inline QVector<PuntoEvolucion> agruparEvolucionDiaria(const QVector<PuntoEvolucion> &puntos)
{
    QHash<QString, PuntoEvolucion> agrupados;
    for (const PuntoEvolucion &punto : puntos) {
        const QString clave = punto.fecha.toString(Qt::ISODate)
                + QStringLiteral("|") + punto.ejercicioId;
        auto it = agrupados.find(clave);
        if (it == agrupados.end() || punto.pesoMaxKg > it->pesoMaxKg) {
            agrupados.insert(clave, punto);
        }
    }

    QVector<PuntoEvolucion> resultado;
    resultado.reserve(agrupados.size());
    for (auto it = agrupados.constBegin(); it != agrupados.constEnd(); ++it) {
        resultado.append(it.value());
    }
    std::sort(resultado.begin(), resultado.end(),
              [](const PuntoEvolucion &a, const PuntoEvolucion &b) {
                  if (a.fecha != b.fecha) {
                      return a.fecha < b.fecha;
                  }
                  if (a.ejercicioNombre != b.ejercicioNombre) {
                      return a.ejercicioNombre < b.ejercicioNombre;
                  }
                  return a.ejercicioId < b.ejercicioId;
              });
    return resultado;
}

} // namespace calculos
} // namespace core
} // namespace gymtrack
