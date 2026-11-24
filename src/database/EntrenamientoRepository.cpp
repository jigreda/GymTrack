#include "EntrenamientoRepository.h"

#include <QHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace gymtrack {
namespace database {

EntrenamientoRepository::EntrenamientoRepository(DatabaseManager *database)
    : m_database(database)
{
}

bool EntrenamientoRepository::fail(const QString &message, QString *error) const
{
    m_lastError = message;
    if (error) {
        *error = message;
    }
    return false;
}

bool EntrenamientoRepository::insertarSeries(QSqlQuery &query,
                                             int entrenamientoId,
                                             const QVector<core::SerieRealizada> &series,
                                             QString *error) const
{
    query.prepare(QStringLiteral(
        "INSERT INTO series_realizadas "
        "(entrenamiento_id, ejercicio_id, ejercicio_nombre, numero_serie, repeticiones, peso_kg) "
        "VALUES (?, ?, ?, ?, ?, ?)"));

    for (core::SerieRealizada serie : series) {
        serie.setEntrenamientoId(entrenamientoId);
        query.addBindValue(entrenamientoId);
        query.addBindValue(serie.ejercicioId());
        query.addBindValue(serie.ejercicioNombre());
        query.addBindValue(serie.numeroSerie());
        query.addBindValue(serie.repeticiones());
        query.addBindValue(serie.pesoKg());
        if (!query.exec()) {
            return fail(QStringLiteral("No se pudo guardar una serie: %1")
                            .arg(query.lastError().text()), error);
        }
    }
    return true;
}

bool EntrenamientoRepository::crear(const core::Entrenamiento &entrenamiento,
                                    int *nuevoId,
                                    QString *error)
{
    if (!m_database || !m_database->isOpen()) {
        return fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
    }

    QSqlDatabase db = m_database->database();
    if (!db.transaction()) {
        return fail(QStringLiteral("No se pudo iniciar la transacción: %1")
                        .arg(db.lastError().text()), error);
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO entrenamientos (rutina_id, rutina_nombre, fecha) VALUES (?, ?, ?)"));
    query.addBindValue(entrenamiento.rutinaId());
    query.addBindValue(entrenamiento.rutinaNombre());
    query.addBindValue(entrenamiento.fecha().toString(Qt::ISODate));
    if (!query.exec()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo registrar el entrenamiento: %1")
                        .arg(query.lastError().text()), error);
    }

    const int id = query.lastInsertId().toInt();
    if (!insertarSeries(query, id, entrenamiento.series(), error)) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo confirmar el entrenamiento: %1")
                        .arg(db.lastError().text()), error);
    }

    if (nuevoId) {
        *nuevoId = id;
    }
    m_lastError.clear();
    return true;
}

bool EntrenamientoRepository::actualizar(const core::Entrenamiento &entrenamiento,
                                         QString *error)
{
    if (!m_database || !m_database->isOpen()) {
        return fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
    }

    QSqlDatabase db = m_database->database();
    if (!db.transaction()) {
        return fail(QStringLiteral("No se pudo iniciar la transacción: %1")
                        .arg(db.lastError().text()), error);
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE entrenamientos SET rutina_id = ?, rutina_nombre = ?, fecha = ? WHERE id = ?"));
    query.addBindValue(entrenamiento.rutinaId());
    query.addBindValue(entrenamiento.rutinaNombre());
    query.addBindValue(entrenamiento.fecha().toString(Qt::ISODate));
    query.addBindValue(entrenamiento.id());
    if (!query.exec() || query.numRowsAffected() <= 0) {
        db.rollback();
        return fail(QStringLiteral("No existe el entrenamiento que se intentó editar."), error);
    }

    query.prepare(QStringLiteral("DELETE FROM series_realizadas WHERE entrenamiento_id = ?"));
    query.addBindValue(entrenamiento.id());
    if (!query.exec()) {
        db.rollback();
        return fail(QStringLiteral("No se pudieron reemplazar las series: %1")
                        .arg(query.lastError().text()), error);
    }

    if (!insertarSeries(query, entrenamiento.id(), entrenamiento.series(), error)) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo confirmar la edición: %1")
                        .arg(db.lastError().text()), error);
    }

    m_lastError.clear();
    return true;
}

bool EntrenamientoRepository::eliminar(int id, QString *error)
{
    if (!m_database || !m_database->isOpen()) {
        return fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
    }

    QSqlDatabase db = m_database->database();
    if (!db.transaction()) {
        return fail(QStringLiteral("No se pudo iniciar la transacción: %1")
                        .arg(db.lastError().text()), error);
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM series_realizadas WHERE entrenamiento_id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        db.rollback();
        return fail(QStringLiteral("No se pudieron eliminar las series: %1")
                        .arg(query.lastError().text()), error);
    }

    query.prepare(QStringLiteral("DELETE FROM entrenamientos WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo eliminar el entrenamiento: %1")
                        .arg(query.lastError().text()), error);
    }
    if (query.numRowsAffected() <= 0) {
        db.rollback();
        return fail(QStringLiteral("No existe el entrenamiento que se intentó eliminar."), error);
    }
    if (!db.commit()) {
        db.rollback();
        return fail(QStringLiteral("No se pudo confirmar la eliminación: %1")
                        .arg(db.lastError().text()), error);
    }

    m_lastError.clear();
    return true;
}

QVector<core::Entrenamiento> EntrenamientoRepository::listar(
        const core::FiltrosProgreso &filtros, QString *error) const
{
    QVector<core::Entrenamiento> result;
    if (!m_database || !m_database->isOpen()) {
        fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
        return result;
    }

    QString sql = QStringLiteral(
        "SELECT e.id, e.rutina_id, e.rutina_nombre, e.fecha, "
        "s.id, s.ejercicio_id, s.ejercicio_nombre, s.numero_serie, s.repeticiones, s.peso_kg "
        "FROM entrenamientos e "
        "LEFT JOIN series_realizadas s ON s.entrenamiento_id = e.id "
        "WHERE 1 = 1");
    if (filtros.desde.isValid()) {
        sql += QStringLiteral(" AND e.fecha >= :desde");
    }
    if (filtros.hasta.isValid()) {
        sql += QStringLiteral(" AND e.fecha <= :hasta");
    }
    if (!filtros.ejercicioId.isEmpty()) {
        sql += QStringLiteral(
            " AND EXISTS (SELECT 1 FROM series_realizadas f "
            "WHERE f.entrenamiento_id = e.id AND f.ejercicio_id = :ejercicio)");
    }
    if (!filtros.rutinaId.isEmpty()) {
        sql += QStringLiteral(" AND e.rutina_id = :rutina");
    }
    sql += QStringLiteral(
        " ORDER BY e.fecha DESC, e.id DESC, s.numero_serie ASC, s.id ASC");

    QSqlQuery query(m_database->database());
    query.prepare(sql);
    if (filtros.desde.isValid()) {
        query.bindValue(QStringLiteral(":desde"), filtros.desde.toString(Qt::ISODate));
    }
    if (filtros.hasta.isValid()) {
        query.bindValue(QStringLiteral(":hasta"), filtros.hasta.toString(Qt::ISODate));
    }
    if (!filtros.ejercicioId.isEmpty()) {
        query.bindValue(QStringLiteral(":ejercicio"), filtros.ejercicioId);
    }
    if (!filtros.rutinaId.isEmpty()) {
        query.bindValue(QStringLiteral(":rutina"), filtros.rutinaId);
    }

    if (!query.exec()) {
        fail(QStringLiteral("No se pudo consultar el historial: %1")
                 .arg(query.lastError().text()), error);
        return result;
    }

    QHash<int, int> indices;
    while (query.next()) {
        const int entrenamientoId = query.value(0).toInt();
        int index = indices.value(entrenamientoId, -1);
        if (index < 0) {
            index = result.size();
            indices.insert(entrenamientoId, index);
            core::Entrenamiento entrenamiento(
                entrenamientoId,
                query.value(1).toString(),
                query.value(2).toString(),
                QDate::fromString(query.value(3).toString(), Qt::ISODate));
            result.append(entrenamiento);
        }

        if (query.isNull(4)) {
            continue;
        }
        const core::SerieRealizada serie(
            entrenamientoId,
            query.value(5).toString(),
            query.value(6).toString(),
            query.value(7).toInt(),
            query.value(8).toInt(),
            query.value(9).toDouble(),
            query.value(4).toInt());
        result[index].series().append(serie);
    }

    m_lastError.clear();
    return result;
}

QVector<core::SerieRealizada> EntrenamientoRepository::seriesDe(int entrenamientoId,
                                                                QString *error) const
{
    QVector<core::SerieRealizada> result;
    if (!m_database || !m_database->isOpen()) {
        fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
        return result;
    }

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "SELECT id, ejercicio_id, ejercicio_nombre, numero_serie, repeticiones, peso_kg "
        "FROM series_realizadas WHERE entrenamiento_id = ? ORDER BY numero_serie ASC, id ASC"));
    query.addBindValue(entrenamientoId);
    if (!query.exec()) {
        fail(QStringLiteral("No se pudieron consultar las series: %1")
                 .arg(query.lastError().text()), error);
        return result;
    }

    while (query.next()) {
        result.append(core::SerieRealizada(
            entrenamientoId,
            query.value(1).toString(),
            query.value(2).toString(),
            query.value(3).toInt(),
            query.value(4).toInt(),
            query.value(5).toDouble(),
            query.value(0).toInt()));
    }
    m_lastError.clear();
    return result;
}

bool EntrenamientoRepository::existe(int id, QString *error) const
{
    if (!m_database || !m_database->isOpen()) {
        fail(QStringLiteral("La base de datos de progreso no está abierta."), error);
        return false;
    }
    QSqlQuery query(m_database->database());
    if (!query.prepare(QStringLiteral("SELECT COUNT(*) FROM entrenamientos WHERE id = ?"))) {
        fail(QStringLiteral("No se pudo preparar la consulta de existencia: %1")
                 .arg(query.lastError().text()), error);
        return false;
    }
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        fail(QStringLiteral("No se pudo comprobar el entrenamiento: %1")
                 .arg(query.lastError().text()), error);
        return false;
    }
    m_lastError.clear();
    return query.value(0).toInt() > 0;
}

} // namespace database
} // namespace gymtrack
