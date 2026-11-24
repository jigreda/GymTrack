#pragma once

#include "Entrenamiento.h"

#include <QString>
#include <QVector>

namespace gymtrack {
namespace core {

/* Exporta el historial ya filtrado a CSV sin tocar la base de datos. */
class HistorialCsvExporter
{
public:
    bool exportar(const QString &ruta,
                  const QVector<Entrenamiento> &sesiones,
                  QString *error = nullptr) const;
};

} // namespace core
} // namespace gymtrack
