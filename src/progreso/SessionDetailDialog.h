#pragma once

#include "core/Entrenamiento.h"
#include "core/ProgresoModels.h"

#include <QDialog>
#include <QVector>

class QLabel;
class QTableWidget;

namespace gymtrack {

/* Detalle de solo lectura de una sesión guardada; nunca modifica SQLite. */
class SessionDetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SessionDetailDialog(const core::Entrenamiento &sesion,
                                 const QVector<core::ComparacionEjercicio> &comparaciones,
                                 QWidget *parent = nullptr);
};

} // namespace gymtrack
