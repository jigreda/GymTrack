#pragma once

#include <QWidget>

class QFrame;

namespace gymtrack {
class StatCard;

namespace core {
class GestorProgreso;
}

/* Pantalla 1: dashboard principal con tarjetas, rutinas, gráfico y tabla. */
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(core::GestorProgreso *manager = nullptr,
                             QWidget *parent = nullptr);

private slots:
    void reloadProgressStats();

private:
    QWidget *buildContent();

    core::GestorProgreso *m_manager = nullptr;
    StatCard *m_workoutsCard = nullptr;
};

} // namespace gymtrack
