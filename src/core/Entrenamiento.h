#pragma once

#include "SerieRealizada.h"

#include <QDate>
#include <QString>
#include <QVector>

namespace gymtrack {
namespace core {

/* Sesión realizada: fecha, rutina de origen (snapshot) y series ejecutadas. */
class Entrenamiento
{
public:
    Entrenamiento() = default;
    Entrenamiento(int id,
                  const QString &rutinaId,
                  const QString &rutinaNombre,
                  const QDate &fecha);

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    QString rutinaId() const { return m_rutinaId; }
    void setRutinaId(const QString &id) { m_rutinaId = id; }

    QString rutinaNombre() const { return m_rutinaNombre; }
    void setRutinaNombre(const QString &nombre) { m_rutinaNombre = nombre; }

    QDate fecha() const { return m_fecha; }
    void setFecha(const QDate &fecha) { m_fecha = fecha; }

    const QVector<SerieRealizada> &series() const { return m_series; }
    QVector<SerieRealizada> &series() { return m_series; }
    void setSeries(const QVector<SerieRealizada> &series) { m_series = series; }

    bool addSerie(const SerieRealizada &serie, QString *error = nullptr);
    bool updateSerie(int index, const SerieRealizada &serie, QString *error = nullptr);
    bool removeSerie(int index);
    bool removeSerieById(int id);

    int nextSerieNumber(const QString &ejercicioId) const;

    bool isValid(QString *error = nullptr) const;
    QString validationError() const;

private:
    int m_id = 0;
    QString m_rutinaId;
    QString m_rutinaNombre;
    QDate m_fecha;
    QVector<SerieRealizada> m_series;
};

} // namespace core
} // namespace gymtrack
