#pragma once

#include "core/WorkoutModels.h"

#include <QString>
#include <QVector>

namespace gymtrack::services {

/*
 * Servicio puro de exportación del historial de entrenamientos (SRP).
 * Mantiene el formateo RFC 4180 y la escritura de archivos desacoplados de la UI.
 */
class ProgressExporter
{
public:
    static QString escapeCsvField(const QString &value);
    static QString toCsv(const QVector<core::Workout> &workouts);
    static bool exportToCsvFile(const QString &filePath,
                                const QVector<core::Workout> &workouts,
                                QString *errorMessage = nullptr);
};

} // namespace gymtrack::services
