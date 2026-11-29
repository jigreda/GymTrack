#include "ProgressExporter.h"

#include "ProgressStatistics.h"

#include <QFile>
#include <QStringList>

namespace gymtrack::services {

QString ProgressExporter::escapeCsvField(const QString &value)
{
    const bool needsQuotes = value.contains(QLatin1Char(','))
            || value.contains(QLatin1Char('"'))
            || value.contains(QLatin1Char('\n'))
            || value.contains(QLatin1Char('\r'));
    if (!needsQuotes) {
        return value;
    }
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QString ProgressExporter::toCsv(const QVector<core::Workout> &workouts)
{
    QStringList lines;
    lines << QStringLiteral("Fecha,Rutina,Ejercicio,Serie,Repeticiones,Peso (kg),Volumen (kg x reps),Notas");

    for (const auto &workout : workouts) {
        const QString dateStr = workout.date.toString(Qt::ISODate);
        const QString routineStr = workout.routineName.isEmpty()
                ? QStringLiteral("Entrenamiento libre")
                : workout.routineName;
        for (const auto &exercise : workout.exercises) {
            for (const auto &set : exercise.sets) {
                const qint64 setVolumeGramReps = static_cast<qint64>(set.reps) * set.weightGrams;
                const QStringList row = {
                    escapeCsvField(dateStr),
                    escapeCsvField(routineStr),
                    escapeCsvField(exercise.exerciseName),
                    QString::number(set.number),
                    QString::number(set.reps),
                    escapeCsvField(formatKg(set.weightGrams)),
                    escapeCsvField(formatVolume(setVolumeGramReps)),
                    escapeCsvField(workout.notes)
                };
                lines << row.join(QLatin1Char(','));
            }
        }
    }

    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

bool ProgressExporter::exportToCsvFile(const QString &filePath,
                                       const QVector<core::Workout> &workouts,
                                       QString *errorMessage)
{
    if (filePath.trimmed().isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("La ruta de exportación está vacía.");
        }
        return false;
    }
    if (workouts.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No hay entrenamientos para exportar.");
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No se pudo abrir el archivo para escritura: %1")
                                .arg(file.errorString());
        }
        return false;
    }

    // BOM UTF-8 para que hojas de cálculo reconozcan acentos correctamente.
    const QByteArray bom("\xEF\xBB\xBF", 3);
    const QByteArray payload = toCsv(workouts).toUtf8();
    if (file.write(bom) != bom.size() || file.write(payload) != payload.size()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No se pudo escribir el archivo CSV: %1")
                                .arg(file.errorString());
        }
        file.close();
        return false;
    }

    file.close();
    return true;
}

} // namespace gymtrack::services
