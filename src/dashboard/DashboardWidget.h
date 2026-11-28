#pragma once

#include <QWidget>

class QHBoxLayout;
class QTableWidget;
class QLabel;
namespace gymtrack {
namespace core { class GymSession; }
class StatCard;
class LineChartWidget;
class PersonalRecordsPanel;

/* Pantalla 1: dashboard principal con tarjetas, rutinas, gráfico y tabla. */
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    DashboardWidget(core::GymSession *session, QWidget *parent);

signals:
    void screenRequested(int index);

private:
    QWidget *buildContent();
    void refresh();
    core::GymSession *m_session = nullptr;
    StatCard *m_exercises = nullptr;
    StatCard *m_routines = nullptr;
    StatCard *m_workouts = nullptr;
    QHBoxLayout *m_routineCards = nullptr;
    QTableWidget *m_recent = nullptr;
    LineChartWidget *m_chart = nullptr;
    PersonalRecordsPanel *m_records = nullptr;
};

} // namespace gymtrack
