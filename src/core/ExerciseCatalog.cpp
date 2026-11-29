#include "ExerciseCatalog.h"

#include <algorithm>

namespace gymtrack {
namespace core {
namespace {

const QVector<Exercise> buildCatalog()
{
    using Cat = TrainingCategory;
    using Group = MuscleGroup;

    return {
        // --- Push: pecho, deltoides anterior/lateral y tríceps ---
        {QStringLiteral("1"), QStringLiteral("Press de banca"), Group::Chest,
         QStringLiteral("Movimiento básico de empuje para pecho y tríceps."), Cat::Push},
        {QStringLiteral("push-02"), QStringLiteral("Press inclinado"), Group::Chest,
         QStringLiteral("Empuje inclinado con barra o mancuernas."), Cat::Push},
        {QStringLiteral("push-03"), QStringLiteral("Press de pecho en máquina"), Group::Chest,
         QStringLiteral("Empuje guiado en máquina para el pecho."), Cat::Push},
        {QStringLiteral("push-04"), QStringLiteral("Aperturas en máquina"), Group::Chest,
         QStringLiteral("Aperturas guiadas para trabajar el pecho."), Cat::Push},
        {QStringLiteral("4"), QStringLiteral("Press militar"), Group::Shoulders,
         QStringLiteral("Empuje vertical para hombros y tríceps."), Cat::Push},
        {QStringLiteral("push-06"), QStringLiteral("Elevaciones laterales"), Group::Shoulders,
         QStringLiteral("Aislamiento del deltoides lateral."), Cat::Push},
        {QStringLiteral("6"), QStringLiteral("Extensión de tríceps"), Group::Triceps,
         QStringLiteral("Extensión de codo en polea o con mancuerna."), Cat::Push},
        {QStringLiteral("push-08"), QStringLiteral("Fondos asistidos"), Group::Triceps,
         QStringLiteral("Empuje de tren superior con asistencia."), Cat::Push},

        // --- Pull: espalda, deltoides posterior y bíceps ---
        {QStringLiteral("2"), QStringLiteral("Dominadas"), Group::Back,
         QStringLiteral("Tracción vertical con peso corporal."), Cat::Pull},
        {QStringLiteral("pull-02"), QStringLiteral("Jalón al pecho"), Group::Back,
         QStringLiteral("Tracción vertical en polea alta."), Cat::Pull},
        {QStringLiteral("pull-03"), QStringLiteral("Remo con barra"), Group::Back,
         QStringLiteral("Tracción horizontal con barra."), Cat::Pull},
        {QStringLiteral("pull-04"), QStringLiteral("Remo en máquina"), Group::Back,
         QStringLiteral("Tracción horizontal guiada en máquina."), Cat::Pull},
        {QStringLiteral("pull-05"), QStringLiteral("Remo en polea"), Group::Back,
         QStringLiteral("Tracción horizontal sentado en polea."), Cat::Pull},
        {QStringLiteral("pull-06"), QStringLiteral("Reverse pec deck"), Group::Shoulders,
         QStringLiteral("Trabajo del deltoides posterior en máquina."), Cat::Pull},
        {QStringLiteral("pull-07"), QStringLiteral("Pájaros"), Group::Shoulders,
         QStringLiteral("Aperturas posteriores con mancuernas."), Cat::Pull},
        {QStringLiteral("5"), QStringLiteral("Curl de bíceps"), Group::Biceps,
         QStringLiteral("Flexión de codo con mancuernas o barra."), Cat::Pull},
        {QStringLiteral("pull-09"), QStringLiteral("Curl martillo"), Group::Biceps,
         QStringLiteral("Curl con agarre neutro para bíceps y antebrazo."), Cat::Pull},

        // --- Legs: cuádriceps, femorales, glúteos, aductores y pantorrillas ---
        {QStringLiteral("3"), QStringLiteral("Sentadilla"), Group::Quadriceps,
         QStringLiteral("Ejercicio compuesto de piernas y core."), Cat::Legs},
        {QStringLiteral("legs-02"), QStringLiteral("Sentadilla hack"), Group::Quadriceps,
         QStringLiteral("Sentadilla guiada en máquina hack."), Cat::Legs},
        {QStringLiteral("legs-03"), QStringLiteral("Prensa"), Group::Quadriceps,
         QStringLiteral("Empuje de piernas en prensa inclinada."), Cat::Legs},
        {QStringLiteral("legs-04"), QStringLiteral("Peso muerto rumano"), Group::Hamstrings,
         QStringLiteral("Bisagra de cadera enfocada en femorales."), Cat::Legs},
        {QStringLiteral("legs-05"), QStringLiteral("Curl femoral"), Group::Hamstrings,
         QStringLiteral("Flexión de rodilla en máquina de femorales."), Cat::Legs},
        {QStringLiteral("legs-06"), QStringLiteral("Extensiones de cuádriceps"), Group::Quadriceps,
         QStringLiteral("Extensión de rodilla en máquina."), Cat::Legs},
        {QStringLiteral("legs-07"), QStringLiteral("Aductores en máquina"), Group::Adductors,
         QStringLiteral("Aducción de cadera en máquina."), Cat::Legs},
        {QStringLiteral("legs-08"), QStringLiteral("Elevaciones de pantorrillas"), Group::Calves,
         QStringLiteral("Flexión plantar de pie o sentado."), Cat::Legs},
        {QStringLiteral("legs-09"), QStringLiteral("Hip thrust"), Group::Glutes,
         QStringLiteral("Extensión de cadera enfocada en glúteos."), Cat::Legs},
    };
}

} // namespace

const QVector<Exercise> &ExerciseCatalog::all()
{
    static const QVector<Exercise> catalog = buildCatalog();
    return catalog;
}

QVector<Exercise> ExerciseCatalog::filter(TrainingCategory category,
                                          const QString &nameSearch,
                                          MuscleGroup group,
                                          const QVector<Exercise> &catalog,
                                          bool includeArchived)
{
    QVector<Exercise> result;
    const QString needle = nameSearch.trimmed();
    for (const Exercise &exercise : catalog) {
        if ((!includeArchived && exercise.archived)
            || (category != TrainingCategory::All
                && category != TrainingCategory::FullBody
                && exercise.category != category)) {
            continue;
        }
        if (group != MuscleGroup::All && exercise.muscleGroup != group) {
            continue;
        }
        if (!needle.isEmpty()
            && !exercise.name.contains(needle, Qt::CaseInsensitive)) {
            continue;
        }
        result.append(exercise);
    }
    return result;
}

QVector<Exercise> ExerciseCatalog::byCategory(TrainingCategory category)
{
    return filter(category);
}

QStringList ExerciseCatalog::names(TrainingCategory category)
{
    QStringList result;
    for (const Exercise &exercise : byCategory(category)) {
        result.append(exercise.name);
    }
    return result;
}

const Exercise *ExerciseCatalog::findById(const QString &id, const QVector<Exercise> &catalog)
{
    for (const Exercise &exercise : catalog) {
        if (exercise.id == id) {
            return &exercise;
        }
    }
    return nullptr;
}

bool ExerciseCatalog::contains(const QString &id)
{
    return findById(id) != nullptr;
}

QString ExerciseCatalog::validationError(const Exercise &exercise)
{
    if (exercise.id.trimmed().isEmpty()) {
        return QStringLiteral("El ejercicio necesita un identificador.");
    }
    if (exercise.name.trimmed().isEmpty()) {
        return QStringLiteral("Escribe un nombre para el ejercicio.");
    }
    if (!isPplCategory(exercise.category)
        || exercise.muscleGroup < MuscleGroup::Chest
        || exercise.muscleGroup > MuscleGroup::Core) {
        return QStringLiteral("Revisa el nombre, grupo muscular y categoría del ejercicio.");
    }
    return {};
}

bool ExerciseCatalog::hasDuplicateActiveName(const Exercise &candidate,
                                             const QVector<Exercise> &catalog)
{
    const QString targetName = candidate.name.trimmed();
    if (targetName.isEmpty()) {
        return false;
    }
    for (const Exercise &existing : catalog) {
        if (existing.archived || existing.id == candidate.id) {
            continue;
        }
        if (existing.name.trimmed().compare(targetName, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

QString ExerciseCatalog::displayCode(const QString &id)
{
    const QString trimmed = id.trimmed();
    // Los ejercicios personalizados usan UUID de 36 caracteres; mostramos un código corto legible.
    if (trimmed.size() == 36 && trimmed.count(QLatin1Char('-')) == 4) {
        return QStringLiteral("USR-%1").arg(trimmed.left(6).toUpper());
    }
    return trimmed;
}

} // namespace core
} // namespace gymtrack
