#pragma once

#include <QString>

namespace gymtrack {
namespace core {

/* Una serie realmente ejecutada. Nunca es la configuración objetivo de una rutina. */
class SerieRealizada
{
public:
    SerieRealizada() = default;
    SerieRealizada(int idEntrenamiento,
                   const QString &ejercicioId,
                   const QString &ejercicioNombre,
                   int numeroSerie,
                   int repeticiones,
                   double pesoKg,
                   int id = 0);

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    int entrenamientoId() const { return m_entrenamientoId; }
    void setEntrenamientoId(int id) { m_entrenamientoId = id; }

    QString ejercicioId() const { return m_ejercicioId; }
    void setEjercicioId(const QString &id) { m_ejercicioId = id; }

    QString ejercicioNombre() const { return m_ejercicioNombre; }
    void setEjercicioNombre(const QString &nombre) { m_ejercicioNombre = nombre; }

    int numeroSerie() const { return m_numeroSerie; }
    void setNumeroSerie(int numero) { m_numeroSerie = numero; }

    int repeticiones() const { return m_repeticiones; }
    void setRepeticiones(int repeticiones) { m_repeticiones = repeticiones; }

    double pesoKg() const { return m_pesoKg; }
    void setPesoKg(double pesoKg) { m_pesoKg = pesoKg; }

    bool isValid(QString *error = nullptr) const;
    QString validationError() const;

private:
    int m_id = 0;
    int m_entrenamientoId = 0;
    QString m_ejercicioId;
    QString m_ejercicioNombre;
    int m_numeroSerie = 0;
    int m_repeticiones = 0;
    double m_pesoKg = 0.0;
};

} // namespace core
} // namespace gymtrack
