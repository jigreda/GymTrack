#include "Entrenamiento.h"

#include <QSet>

namespace gymtrack {
namespace core {

Entrenamiento::Entrenamiento(int id,
                             const QString &rutinaId,
                             const QString &rutinaNombre,
                             const QDate &fecha)
    : m_id(id)
    , m_rutinaId(rutinaId)
    , m_rutinaNombre(rutinaNombre)
    , m_fecha(fecha)
{
}

bool Entrenamiento::addSerie(const SerieRealizada &serie, QString *error)
{
    SerieRealizada copia = serie;
    if (copia.entrenamientoId() == 0 && m_id > 0) {
        copia.setEntrenamientoId(m_id);
    }
    if (copia.numeroSerie() <= 0) {
        copia.setNumeroSerie(nextSerieNumber(copia.ejercicioId()));
    }
    if (!copia.isValid(error)) {
        return false;
    }

    const QString clave = copia.ejercicioId() + QStringLiteral("|")
            + QString::number(copia.numeroSerie());
    for (const SerieRealizada &existente : m_series) {
        if (existente.ejercicioId() + QStringLiteral("|")
                    + QString::number(existente.numeroSerie())
                == clave) {
            if (error) {
                *error = QStringLiteral("El número de serie ya existe para este ejercicio.");
            }
            return false;
        }
    }

    m_series.append(copia);
    return true;
}

bool Entrenamiento::updateSerie(int index, const SerieRealizada &serie, QString *error)
{
    if (index < 0 || index >= m_series.size()) {
        if (error) {
            *error = QStringLiteral("No existe la serie seleccionada.");
        }
        return false;
    }

    SerieRealizada copia = serie;
    copia.setId(m_series.at(index).id());
    copia.setEntrenamientoId(m_id > 0 ? m_id : m_series.at(index).entrenamientoId());
    if (!copia.isValid(error)) {
        return false;
    }

    const QString clave = copia.ejercicioId() + QStringLiteral("|")
            + QString::number(copia.numeroSerie());
    for (int i = 0; i < m_series.size(); ++i) {
        if (i == index) {
            continue;
        }
        const SerieRealizada &existente = m_series.at(i);
        if (existente.ejercicioId() + QStringLiteral("|")
                    + QString::number(existente.numeroSerie())
                == clave) {
            if (error) {
                *error = QStringLiteral("El número de serie ya existe para este ejercicio.");
            }
            return false;
        }
    }

    m_series[index] = copia;
    return true;
}

bool Entrenamiento::removeSerie(int index)
{
    if (index < 0 || index >= m_series.size()) {
        return false;
    }
    m_series.removeAt(index);
    return true;
}

bool Entrenamiento::removeSerieById(int id)
{
    for (int i = 0; i < m_series.size(); ++i) {
        if (m_series.at(i).id() == id) {
            m_series.removeAt(i);
            return true;
        }
    }
    return false;
}

int Entrenamiento::nextSerieNumber(const QString &ejercicioId) const
{
    int maximo = 0;
    for (const SerieRealizada &serie : m_series) {
        if (serie.ejercicioId() == ejercicioId) {
            maximo = qMax(maximo, serie.numeroSerie());
        }
    }
    return maximo + 1;
}

QString Entrenamiento::validationError() const
{
    if (m_id < 0) {
        return QStringLiteral("El identificador del entrenamiento no es válido.");
    }
    if (!m_fecha.isValid()) {
        return QStringLiteral("La fecha del entrenamiento no es válida.");
    }
    if (m_rutinaId.trimmed().isEmpty()) {
        return QStringLiteral("Debe seleccionar una rutina existente.");
    }
    if (m_rutinaNombre.trimmed().isEmpty()) {
        return QStringLiteral("La rutina debe tener un nombre.");
    }
    if (m_series.isEmpty()) {
        return QStringLiteral("No se puede guardar un entrenamiento sin series.");
    }

    QSet<QString> claves;
    for (const SerieRealizada &serie : m_series) {
        const QString error = serie.validationError();
        if (!error.isEmpty()) {
            return error;
        }
        const QString clave = serie.ejercicioId() + QStringLiteral("|")
                + QString::number(serie.numeroSerie());
        if (claves.contains(clave)) {
            return QStringLiteral("Hay series repetidas para el mismo ejercicio.");
        }
        claves.insert(clave);
    }
    return QString();
}

bool Entrenamiento::isValid(QString *error) const
{
    const QString message = validationError();
    if (error && !message.isEmpty()) {
        *error = message;
    }
    return message.isEmpty();
}

} // namespace core
} // namespace gymtrack
