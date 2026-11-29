#pragma once

#include "core/RoutineModels.h"
#include <QSqlDatabase>

namespace gymtrack::persistence {

class CatalogRepository
{
public:
    explicit CatalogRepository(QSqlDatabase db) : m_db(db) {}
    void seedExercises();
    QString localUserName() const;
    void updateLocalUserName(const QString &name);
    QVector<core::Exercise> exercises() const;
    QVector<core::Routine> routines() const;
    void saveExercise(const core::Exercise &exercise);
    void archiveExercise(const QString &id);
    void restoreExercise(const QString &id);
    void saveRoutine(const core::Routine &routine);
    void archiveRoutine(const QString &id);
private:
    QSqlDatabase m_db;
};

} // namespace gymtrack::persistence
