#pragma once

#include "core/ProgresoModels.h"

#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QTableWidget;

namespace gymtrack {
class LineChartWidget;
class StatCard;

namespace core {
class GestorProgreso;
class GymSession;
}

/* Pantalla 4: historial real, filtros, estadísticas y evolución del progreso. */
class ProgresoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProgresoWidget(core::GymSession *session,
                            core::GestorProgreso *manager = nullptr,
                            QWidget *parent = nullptr);

private slots:
    void openWorkoutDialog();
    void applyFilters();
    void clearFilters();
    void reloadAll();
    void showWorkoutDetails(int id);
    void editWorkout(int id);
    void removeWorkout(int id);
    void exportarHistorial();

private:
    QWidget *buildContent();
    core::FiltrosProgreso filtrosActuales() const;
    void actualizarEstadoSqlite();
    void reloadHistory();
    void reloadStats();
    void reloadEvolution();

    core::GymSession *m_session = nullptr;
    core::GestorProgreso *m_manager = nullptr;
    /* Única fuente de filtros para historial, evolución, gráfico y tarjetas. */
    core::FiltrosProgreso m_filtros;

    QDateEdit *m_fromDate = nullptr;
    QDateEdit *m_toDate = nullptr;
    QComboBox *m_exerciseFilter = nullptr;
    QTableWidget *m_historyTable = nullptr;
    QTableWidget *m_evolutionTable = nullptr;
    LineChartWidget *m_chart = nullptr;
    StatCard *m_totalCard = nullptr;
    StatCard *m_maxCard = nullptr;
    StatCard *m_lastCard = nullptr;
    QLabel *m_volumeLabel = nullptr;
    QLabel *m_recordsLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
};

} // namespace gymtrack
