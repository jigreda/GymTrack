#pragma once

#include <QWidget>

namespace gymtrack {
namespace core {
class GymSession;
}

/* Pantalla 4: seguimiento visual de entrenamientos (módulo de Jaime). */
class ProgresoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProgresoWidget(core::GymSession *session, QWidget *parent = nullptr);

private slots:
    void openWorkoutDialog();
    void applyFiltersDemo();

private:
    QWidget *buildContent();

    core::GymSession *m_session = nullptr;
};

} // namespace gymtrack
