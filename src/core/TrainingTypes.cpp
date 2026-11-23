#include "TrainingTypes.h"

namespace gymtrack {
namespace core {

QString categoryLabel(TrainingCategory category)
{
    switch (category) {
    case TrainingCategory::All:
        return QStringLiteral("Todos");
    case TrainingCategory::Push:
        return QStringLiteral("Push");
    case TrainingCategory::Pull:
        return QStringLiteral("Pull");
    case TrainingCategory::Legs:
        return QStringLiteral("Legs");
    case TrainingCategory::FullBody:
        return QStringLiteral("Full Body");
    }
    return QStringLiteral("Todos");
}

QString categoryKey(TrainingCategory category)
{
    switch (category) {
    case TrainingCategory::Push:
        return QStringLiteral("push");
    case TrainingCategory::Pull:
        return QStringLiteral("pull");
    case TrainingCategory::Legs:
        return QStringLiteral("legs");
    case TrainingCategory::FullBody:
        return QStringLiteral("fullbody");
    case TrainingCategory::All:
    default:
        return QStringLiteral("all");
    }
}

TrainingCategory categoryFromLabel(const QString &label)
{
    const QString normalized = label.trimmed();
    if (normalized.compare(categoryLabel(TrainingCategory::Push), Qt::CaseInsensitive) == 0) {
        return TrainingCategory::Push;
    }
    if (normalized.compare(categoryLabel(TrainingCategory::Pull), Qt::CaseInsensitive) == 0) {
        return TrainingCategory::Pull;
    }
    if (normalized.compare(categoryLabel(TrainingCategory::Legs), Qt::CaseInsensitive) == 0) {
        return TrainingCategory::Legs;
    }
    if (normalized.compare(categoryLabel(TrainingCategory::FullBody), Qt::CaseInsensitive) == 0) {
        return TrainingCategory::FullBody;
    }
    return TrainingCategory::All;
}

TrainingCategory categoryFromKey(const QString &key)
{
    const QString normalized = key.trimmed().toLower();
    if (normalized == categoryKey(TrainingCategory::Push)) {
        return TrainingCategory::Push;
    }
    if (normalized == categoryKey(TrainingCategory::Pull)) {
        return TrainingCategory::Pull;
    }
    if (normalized == categoryKey(TrainingCategory::Legs)) {
        return TrainingCategory::Legs;
    }
    if (normalized == categoryKey(TrainingCategory::FullBody)) {
        return TrainingCategory::FullBody;
    }
    return TrainingCategory::All;
}

bool isPplCategory(TrainingCategory category)
{
    return category == TrainingCategory::Push
        || category == TrainingCategory::Pull
        || category == TrainingCategory::Legs;
}

QString muscleGroupLabel(MuscleGroup group)
{
    switch (group) {
    case MuscleGroup::Chest:
        return QStringLiteral("Pecho");
    case MuscleGroup::Back:
        return QStringLiteral("Espalda");
    case MuscleGroup::Shoulders:
        return QStringLiteral("Hombros");
    case MuscleGroup::Biceps:
        return QStringLiteral("Bíceps");
    case MuscleGroup::Triceps:
        return QStringLiteral("Tríceps");
    case MuscleGroup::Quadriceps:
        return QStringLiteral("Cuádriceps");
    case MuscleGroup::Hamstrings:
        return QStringLiteral("Femorales");
    case MuscleGroup::Glutes:
        return QStringLiteral("Glúteos");
    case MuscleGroup::Adductors:
        return QStringLiteral("Aductores");
    case MuscleGroup::Calves:
        return QStringLiteral("Pantorrillas");
    case MuscleGroup::Core:
        return QStringLiteral("Abdomen");
    case MuscleGroup::All:
    default:
        return QStringLiteral("Todos");
    }
}

MuscleGroup muscleGroupFromLabel(const QString &label)
{
    const QString normalized = label.trimmed();
    const QStringList groups = muscleGroupLabels();
    for (int i = 1; i < groups.size(); ++i) {
        if (normalized.compare(groups.at(i), Qt::CaseInsensitive) == 0) {
            return static_cast<MuscleGroup>(i);
        }
    }
    return MuscleGroup::All;
}

QStringList muscleGroupLabels()
{
    return {
        QStringLiteral("Todos"),
        muscleGroupLabel(MuscleGroup::Chest),
        muscleGroupLabel(MuscleGroup::Back),
        muscleGroupLabel(MuscleGroup::Shoulders),
        muscleGroupLabel(MuscleGroup::Biceps),
        muscleGroupLabel(MuscleGroup::Triceps),
        muscleGroupLabel(MuscleGroup::Quadriceps),
        muscleGroupLabel(MuscleGroup::Hamstrings),
        muscleGroupLabel(MuscleGroup::Glutes),
        muscleGroupLabel(MuscleGroup::Adductors),
        muscleGroupLabel(MuscleGroup::Calves),
        muscleGroupLabel(MuscleGroup::Core),
    };
}

QStringList pplFilterLabels()
{
    return {
        categoryLabel(TrainingCategory::All),
        categoryLabel(TrainingCategory::Push),
        categoryLabel(TrainingCategory::Pull),
        categoryLabel(TrainingCategory::Legs),
    };
}

TrainingCategory categoryFromFilterIndex(int index)
{
    switch (index) {
    case 1:
        return TrainingCategory::Push;
    case 2:
        return TrainingCategory::Pull;
    case 3:
        return TrainingCategory::Legs;
    case 0:
    default:
        return TrainingCategory::All;
    }
}

int filterIndexFromCategory(TrainingCategory category)
{
    switch (category) {
    case TrainingCategory::Push:
        return 1;
    case TrainingCategory::Pull:
        return 2;
    case TrainingCategory::Legs:
        return 3;
    case TrainingCategory::All:
    case TrainingCategory::FullBody:
    default:
        return 0;
    }
}

} // namespace core
} // namespace gymtrack
