#pragma once

#include "TrainingTypes.h"

#include <QVector>

namespace gymtrack {
namespace core {

struct Exercise {
    QString id;
    QString name;
    MuscleGroup muscleGroup = MuscleGroup::All;
    QString description;
    TrainingCategory category = TrainingCategory::All;
    bool archived = false;
};

/* Catálogo inicial y helpers puros; las pantallas reciben el catálogo de SQLite. */
class ExerciseCatalog
{
public:
    static const QVector<Exercise> &all();

    static QVector<Exercise> filter(TrainingCategory category = TrainingCategory::All,
                                    const QString &nameSearch = QString(),
                                    MuscleGroup group = MuscleGroup::All,
                                    const QVector<Exercise> &catalog = all());

    static QVector<Exercise> byCategory(TrainingCategory category);
    static QStringList names(TrainingCategory category = TrainingCategory::All);

    static const Exercise *findById(const QString &id, const QVector<Exercise> &catalog = all());
    static bool contains(const QString &id);
};

} // namespace core
} // namespace gymtrack
