#include "SerieRealizada.h"

#include <cmath>

namespace gymtrack {
namespace core {

SerieRealizada::SerieRealizada(int idEntrenamiento,
                               const QString &ejercicioId,
                               const QString &ejercicioNombre,
                               int numeroSerie,
                               int repeticiones,
                               double pesoKg,
                               int id)
    : m_id(id)
    , m_entrenamientoId(idEntrenamiento)
    , m_ejercicioId(ejercicioId)
    , m_ejercicioNombre(ejercicioNombre)
    , m_numeroSerie(numeroSerie)
    , m_repeticiones(repeticiones)
    , m_pesoKg(pesoKg)
{
}

QString SerieRealizada::validationError() const
{
    if (m_id < 0) {
        return QStringLiteral("El identificador de la serie no es válido.");
    }
    if (m_entrenamientoId < 0) {
        return QStringLiteral("El identificador del entrenamiento no es válido.");
    }
    if (m_ejercicioId.trimmed().isEmpty()) {
        return QStringLiteral("La serie debe indicar un ejercicio válido.");
    }
    if (m_numeroSerie <= 0) {
        return QStringLiteral("El número de serie debe ser mayor que cero.");
    }
    if (m_repeticiones <= 0) {
        return QStringLiteral("Las repeticiones deben ser mayores que cero.");
    }
    if (!std::isfinite(m_pesoKg) || m_pesoKg < 0.0) {
        return QStringLiteral("El peso no puede ser negativo.");
    }
    return QString();
}

bool SerieRealizada::isValid(QString *error) const
{
    const QString message = validationError();
    if (error && !message.isEmpty()) {
        *error = message;
    }
    return message.isEmpty();
}

} // namespace core
} // namespace gymtrack
