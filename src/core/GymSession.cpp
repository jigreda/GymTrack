#include "GymSession.h"

namespace gymtrack {
namespace core {

GymSession::GymSession(QObject *parent)
    : QObject(parent)
    , m_routines(RoutineCatalog::demoRoutines())
{
}

Routine *GymSession::findRoutine(const QString &id)
{
    const int index = indexOfRoutine(id);
    return index < 0 ? nullptr : &m_routines[index];
}

const Routine *GymSession::findRoutine(const QString &id) const
{
    const int index = indexOfRoutine(id);
    return index < 0 ? nullptr : &m_routines.at(index);
}

int GymSession::indexOfRoutine(const QString &id) const
{
    for (int i = 0; i < m_routines.size(); ++i) {
        if (m_routines.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

bool GymSession::upsertRoutine(const Routine &routine)
{
    const int index = indexOfRoutine(routine.id);
    if (index < 0) {
        m_routines.append(routine);
    } else {
        m_routines[index] = routine;
    }
    emit routinesChanged();
    return true;
}

bool GymSession::removeRoutine(const QString &id)
{
    const int index = indexOfRoutine(id);
    if (index < 0) {
        return false;
    }
    m_routines.removeAt(index);
    emit routinesChanged();
    return true;
}

QStringList GymSession::routineNames() const
{
    QStringList names;
    for (const Routine &routine : m_routines) {
        names.append(routine.name);
    }
    return names;
}

QStringList GymSession::exerciseNamesForRoutine(const QString &id) const
{
    QStringList names;
    const Routine *routine = findRoutine(id);
    if (!routine) {
        return names;
    }

    for (const RoutineExercise &item : routine->exercises) {
        const Exercise *exercise = ExerciseCatalog::findById(item.exerciseId);
        if (exercise) {
            names.append(exercise->name);
        }
    }
    return names;
}

} // namespace core
} // namespace gymtrack
