#pragma once

#include "DatabaseManager.h"
#include "core/Entrenamiento.h"
#include "core/ProgresoModels.h"

#include <QVector>

class QSqlQuery;

namespace gymtrack {
namespace database {

/* Acceso SQL del módulo de progreso. Los widgets nunca ejecutan consultas. */
class EntrenamientoRepository
{
public:
    explicit EntrenamientoRepository(DatabaseManager *database);

    bool crear(const core::Entrenamiento &entrenamiento,
               int *nuevoId = nullptr,
               QString *error = nullptr);
    bool actualizar(const core::Entrenamiento &entrenamiento, QString *error = nullptr);
    bool eliminar(int id, QString *error = nullptr);

    QVector<core::Entrenamiento> listar(const core::FiltrosProgreso &filtros = {},
                                        QString *error = nullptr) const;
    QVector<core::SerieRealizada> seriesDe(int entrenamientoId, QString *error = nullptr) const;
    bool existe(int id, QString *error = nullptr) const;

    QString lastError() const { return m_lastError; }

private:
    bool fail(const QString &message, QString *error) const;
    bool insertarSeries(QSqlQuery &query,
                        int entrenamientoId,
                        const QVector<core::SerieRealizada> &series,
                        QString *error) const;

    DatabaseManager *m_database = nullptr;
    mutable QString m_lastError;
};

} // namespace database
} // namespace gymtrack
