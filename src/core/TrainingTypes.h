#pragma once

#include <QString>
#include <QStringList>

namespace gymtrack {
namespace core {

/* Clasificación principal del esquema Push/Pull/Legs. */
enum class TrainingCategory {
    All,
    Push,
    Pull,
    Legs,
    FullBody
};

/* Grupo muscular principal. "All" se usa únicamente como filtro. */
enum class MuscleGroup {
    All,
    Chest,
    Back,
    Shoulders,
    Biceps,
    Triceps,
    Quadriceps,
    Hamstrings,
    Glutes,
    Adductors,
    Calves,
    Core
};

QString categoryLabel(TrainingCategory category);
QString categoryKey(TrainingCategory category);
TrainingCategory categoryFromLabel(const QString &label);
TrainingCategory categoryFromKey(const QString &key);
bool isPplCategory(TrainingCategory category);

QString muscleGroupLabel(MuscleGroup group);
MuscleGroup muscleGroupFromLabel(const QString &label);
QStringList muscleGroupLabels();

/* Etiquetas de los filtros del catálogo: Todos | Push | Pull | Legs. */
QStringList pplFilterLabels();
TrainingCategory categoryFromFilterIndex(int index);
int filterIndexFromCategory(TrainingCategory category);

} // namespace core
} // namespace gymtrack
