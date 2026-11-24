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
    /* Filtro interno: permite reutilizar el gestor sin duplicar consultas. */
    QString rutinaId;

    bool esValido(QString *error = nullptr) const;

    bool operator==(const FiltrosProgreso &otro) const
    {
        return desde == otro.desde && hasta == otro.hasta
            && ejercicioId == otro.ejercicioId && rutinaId == otro.rutinaId;
    }
    bool operator!=(const FiltrosProgreso &otro) const { return !(*this == otro); }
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
    int repeticiones = 0;
    double volumenKg = 0.0;
    QDate fecha;
};

/* Comparación contextual de un ejercicio frente a su sesión anterior. */
struct ComparacionEjercicio {
    QString ejercicioId;
    QString ejercicioNombre;
    bool tieneSesionAnterior = false;
    QDate fechaAnterior;
    QDate fechaActual;
    double pesoAnteriorKg = 0.0;
    double pesoActualKg = 0.0;
    int repeticionesAnterior = 0;
    int repeticionesActual = 0;
    double diferenciaKg = 0.0;
};

struct EstadisticasProgreso {
    int totalEntrenamientos = 0;
    QVector<RegistroMaximo> maximos;
    QString ultimaRutina;
    QDate ultimaFecha;
    /* Suma de peso externo x repeticiones de las sesiones consultadas. */
    double volumenTotalKg = 0.0;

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
    /* Con filtro por ejercicio, las métricas se limitan a ese ejercicio. */
    bool filtradoPorEjercicio = false;
    QString ejercicioFiltradoNombre;
    double volumenKg = 0.0;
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
