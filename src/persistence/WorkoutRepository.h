#pragma once

#include "core/WorkoutModels.h"
#include <QSqlDatabase>

namespace gymtrack::persistence {

class WorkoutRepository
{
public:
    explicit WorkoutRepository(QSqlDatabase db) : m_db(db) {}
    QVector<core::Workout> all() const;
    void save(const core::Workout &workout);
    void remove(const QString &id);
private:
    QSqlDatabase m_db;
};

} // namespace gymtrack::persistence
