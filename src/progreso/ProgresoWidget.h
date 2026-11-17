#pragma once

#include <QWidget>

namespace gymtrack {

/* Pantalla 4: seguimiento visual de entrenamientos (módulo de Jaime). */
class ProgresoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProgresoWidget(QWidget *parent = nullptr);

private slots:
    void openWorkoutDialog();
    void applyFiltersDemo();

private:
    QWidget *buildContent();
};

} // namespace gymtrack
