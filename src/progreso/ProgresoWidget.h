#pragma once

#include "core/WorkoutModels.h"

#include <QSet>
#include <QWidget>

class QButtonGroup;
class QComboBox;
class QDateEdit;
class QLabel;
class QPushButton;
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
    void refreshRoutines();
    void applyQuickFilter(int id);
    void onDateFilterChanged();
    void clearFilters();
    void exportCsv();
    void toggleWorkoutDetail(const QString &workoutId, QPushButton *button);

private:
    QWidget *buildContent();
    void insertWorkoutDetails(int row, const core::Workout &workout);
    void selectWorkoutRow(const QString &workoutId);

    core::GymSession *m_session = nullptr;
    // Debe crearse antes que cualquier otro QComboBox (compatibilidad con tests).
    QComboBox *m_exerciseCombo = nullptr;
    QComboBox *m_routineCombo = nullptr;
    QDateEdit *m_from = nullptr;
    QDateEdit *m_to = nullptr;
    QButtonGroup *m_filterGroup = nullptr;
    QPushButton *m_exportCsvButton = nullptr;
    QLabel *m_hint = nullptr;
    QLabel *m_historyEmpty = nullptr;
    QLabel *m_recordsEmpty = nullptr;
    QLabel *m_frequencyEmpty = nullptr;
    StatCard *m_count = nullptr;
    StatCard *m_max = nullptr;
    StatCard *m_volume = nullptr;
    StatCard *m_days = nullptr;
    QTableWidget *m_history = nullptr;
    QTableWidget *m_records = nullptr;
    QTableWidget *m_frequency = nullptr;
    LineChartWidget *m_chart = nullptr;

    QVector<core::Workout> m_visibleWorkouts;
    QSet<QString> m_expandedWorkouts;
};

} // namespace gymtrack
