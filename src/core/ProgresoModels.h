#pragma once

#include <QDate>
#include <QString>
#include <QVector>
#include <QtGlobal>

namespace gymtrack {
namespace core {

/* Filtros del historial. Todos son opcionales y pueden combinarse. */
struct FiltrosProgreso {
    QDate desde;
    QDate hasta;
    QString ejercicioId;

    bool esValido(QString *error = nullptr) const;
};

/* Una fila de la tabla de evolución: peso máximo de un ejercicio en una sesión. */
struct PuntoEvolucion {
    QDate fecha;
    QString ejercicioId;
    QString ejercicioNombre;
    double pesoMaxKg = 0.0;
};

/* Récord de peso máximo por ejercicio, sin confundirlo con una repetición máxima. */
struct RegistroMaximo {
    QString ejercicioId;
    QString ejercicioNombre;
    double pesoMaxKg = 0.0;
    QDate fecha;
};

struct EstadisticasProgreso {
    int totalEntrenamientos = 0;
    QVector<RegistroMaximo> maximos;
    QString ultimaRutina;
    QDate ultimaFecha;

    double pesoMaximoGlobal() const;
};

/* Vista agregada de una sesión para el historial de ProgresoWidget. */
struct FilaHistorial {
    int entrenamientoId = 0;
    QDate fecha;
    QString rutinaNombre;
    QString ejercicios;
    int numeroSeries = 0;
    QString repeticiones;
    double pesoMaxKg = 0.0;
};

inline bool FiltrosProgreso::esValido(QString *error) const
{
    if (desde.isValid() && hasta.isValid() && desde > hasta) {
        if (error) {
            *error = QStringLiteral("La fecha inicial no puede ser posterior a la fecha final.");
        }
        return false;
    }
    return true;
}

inline double EstadisticasProgreso::pesoMaximoGlobal() const
{
    double maximo = 0.0;
    for (const RegistroMaximo &registro : maximos) {
        maximo = qMax(maximo, registro.pesoMaxKg);
    }
    return maximo;
}

} // namespace core
} // namespace gymtrack
