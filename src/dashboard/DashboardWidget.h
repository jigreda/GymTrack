#pragma once

#include <QWidget>

namespace gymtrack {

/* Pantalla 1: dashboard principal con tarjetas, rutinas, gráfico y tabla. */
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);

private:
    QWidget *buildContent();
};

} // namespace gymtrack
