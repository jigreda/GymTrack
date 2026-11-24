#pragma once

#include "Entrenamiento.h"
#include "ProgresoModels.h"
#include "database/DatabaseManager.h"
#include "database/EntrenamientoRepository.h"

#include <QObject>
#include <QVector>

namespace gymtrack {
namespace core {

/* Fachada de dominio del módulo de progreso: CRUD, filtros y estadísticas. */
class GestorProgreso : public QObject
{
    Q_OBJECT

public:
    explicit GestorProgreso(const QString &databasePath = database::DatabaseManager::defaultDatabasePath(),
                            const QString &connectionName = QString(),
                            QObject *parent = nullptr);

    bool isReady() const { return m_database.isOpen(); }
    QString lastError() const { return m_lastError; }

    bool registrar(const Entrenamiento &entrenamiento, QString *error = nullptr);
    bool actualizar(const Entrenamiento &entrenamiento, QString *error = nullptr);
    bool eliminar(int id, QString *error = nullptr);

    QVector<Entrenamiento> entrenamientos(const FiltrosProgreso &filtros = {}) const;
    Entrenamiento buscarPorId(int id) const;
    QVector<Entrenamiento> buscarPorFecha(const QDate &fecha) const;
    QVector<Entrenamiento> filtrarPorEjercicio(const QString &ejercicioId) const;
    QVector<SerieRealizada> series(int entrenamientoId) const;

    QVector<FilaHistorial> historial(const FiltrosProgreso &filtros = {}) const;
    EstadisticasProgreso estadisticas() const;
    double pesoMaximo(const QString &ejercicioId) const;
    QVector<PuntoEvolucion> evolucion(const QString &ejercicioId) const;
    QVector<PuntoEvolucion> evolucionTodos() const;

signals:
    void progresoChanged();

private:
    bool fail(const QString &message, QString *error);
    QVector<PuntoEvolucion> evolucionTodosSegun(const FiltrosProgreso &filtros) const;

    database::DatabaseManager m_database;
    database::EntrenamientoRepository m_repository;
    QString m_lastError;
};

} // namespace core
} // namespace gymtrack
