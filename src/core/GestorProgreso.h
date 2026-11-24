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

    /* Las lecturas informan de errores sin confundirlos con listas vacías. */
    QVector<Entrenamiento> entrenamientos(const FiltrosProgreso &filtros = {},
                                          QString *error = nullptr) const;
    Entrenamiento buscarPorId(int id, QString *error = nullptr) const;
    QVector<Entrenamiento> buscarPorFecha(const QDate &fecha) const;
    QVector<Entrenamiento> filtrarPorEjercicio(const QString &ejercicioId) const;
    QVector<SerieRealizada> series(int entrenamientoId, QString *error = nullptr) const;

    QVector<FilaHistorial> historial(const FiltrosProgreso &filtros = {},
                                     QString *error = nullptr) const;
    EstadisticasProgreso estadisticas(const FiltrosProgreso &filtros = {},
                                      QString *error = nullptr) const;
    double pesoMaximo(const QString &ejercicioId,
                      const FiltrosProgreso &filtros = {}) const;
    QVector<PuntoEvolucion> evolucion(const QString &ejercicioId,
                                      const FiltrosProgreso &filtros = {}) const;
    QVector<PuntoEvolucion> evolucionTodos(const FiltrosProgreso &filtros = {}) const;

    /* Utilidades para las mejoras de Progreso 2.0. */
    QVector<ComparacionEjercicio> compararSesionAnterior(int entrenamientoId) const;
    QVector<Entrenamiento> ultimaSesionPorRutina(const QString &rutinaId,
                                                 QString *error = nullptr) const;
    bool exportarHistorialCsv(const QString &ruta,
                              const FiltrosProgreso &filtros = {},
                              QString *error = nullptr) const;

signals:
    void progresoChanged();

private:
    bool fail(const QString &message, QString *error);
    QVector<PuntoEvolucion> evolucionTodosSegun(const FiltrosProgreso &filtros) const;
    void setLastError(const QString &message) const;

    database::DatabaseManager m_database;
    database::EntrenamientoRepository m_repository;
    mutable QString m_lastError;
};

} // namespace core
} // namespace gymtrack
