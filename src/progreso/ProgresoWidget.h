#pragma once

#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QTableWidget;

namespace gymtrack {
class StatCard;
class LineChartWidget;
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
    void refresh();
    void refreshExercises();

private:
    QWidget *buildContent();

    core::GymSession *m_session = nullptr;
    QComboBox *m_exerciseCombo = nullptr;
    QDateEdit *m_from = nullptr;
    QDateEdit *m_to = nullptr;
    QLabel *m_hint = nullptr;
    StatCard *m_count = nullptr;
    StatCard *m_max = nullptr;
    StatCard *m_volume = nullptr;
    StatCard *m_days = nullptr;
    QTableWidget *m_history = nullptr;
    QTableWidget *m_records = nullptr;
    QTableWidget *m_frequency = nullptr;
    LineChartWidget *m_chart = nullptr;
};

} // namespace gymtrack
