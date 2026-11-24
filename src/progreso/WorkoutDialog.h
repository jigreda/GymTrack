#pragma once

#include <QDialog>
#include <QSet>
#include <QString>
#include <QVector>

#include "core/Entrenamiento.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace gymtrack {
namespace core {
class GestorProgreso;
class GymSession;
}

/* Registro/edición de una sesión real usando solo los ejercicios de su rutina. */
class WorkoutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WorkoutDialog(core::GymSession *session,
                           core::GestorProgreso *manager = nullptr,
                           QWidget *parent = nullptr);
    WorkoutDialog(core::GymSession *session,
                  core::GestorProgreso *manager,
                  int entrenamientoId,
                  QWidget *parent = nullptr);

    QString selectedRoutineId() const;
    QString selectedExerciseId() const;
    int editedWorkoutId() const { return m_editedId; }

private slots:
    void updateExerciseCombo();
    void addOrUpdateSerie();
    void copiarSerieAnterior();
    void usarUltimaSesion();
    void onSerieCellClicked(int row, int column);

private:
    void buildUi();
    void loadForEdit(int id);
    void rebuildSeriesTable();
    void removeSerieInRow(int row);
    void clearSerieInputs();
    void saveWorkout();

    core::GymSession *m_session = nullptr;
    core::GestorProgreso *m_manager = nullptr;
    int m_editedId = 0;

    QDateEdit *m_dateEdit = nullptr;
    QComboBox *m_routineCombo = nullptr;
    QComboBox *m_exerciseCombo = nullptr;
    QLabel *m_hintLabel = nullptr;
    QSpinBox *m_numeroSerieSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QTableWidget *m_seriesTable = nullptr;
    QPushButton *m_addSerieButton = nullptr;
    QPushButton *m_saveButton = nullptr;

    QVector<core::SerieRealizada> m_series;
    QSet<QString> m_historicalExerciseIds;
    int m_selectedSerieRow = -1;
    bool m_saving = false;
};

} // namespace gymtrack
