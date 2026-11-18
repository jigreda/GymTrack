#pragma once

#include "RoutineModels.h"

#include <QObject>

namespace gymtrack {
namespace core {

/*
 * Repositorio en memoria compartido por Rutinas y Progreso.
 * No usa SQLite: los cambios viven solo durante la sesión de la aplicación.
 */
class GymSession : public QObject
{
    Q_OBJECT

public:
    explicit GymSession(QObject *parent = nullptr);

    const QVector<Routine> &routines() const { return m_routines; }
    int routineCount() const { return m_routines.size(); }

    Routine *findRoutine(const QString &id);
    const Routine *findRoutine(const QString &id) const;
    int indexOfRoutine(const QString &id) const;

    bool upsertRoutine(const Routine &routine);
    bool removeRoutine(const QString &id);

    QStringList routineNames() const;
    QStringList exerciseNamesForRoutine(const QString &id) const;

signals:
    void routinesChanged();

private:
    QVector<Routine> m_routines;
};

} // namespace core
} // namespace gymtrack
