#pragma once

#include <QDialog>
#include <QString>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;

namespace gymtrack {
namespace core {
class GymSession;
}

/* Registro de una serie usando solo los ejercicios de la rutina elegida. */
class WorkoutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WorkoutDialog(core::GymSession *session, QWidget *parent = nullptr);

    QString selectedRoutineId() const;
    QString selectedExerciseId() const;

private slots:
    void updateExerciseCombo();

private:
    void buildUi();

    core::GymSession *m_session = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QComboBox *m_routineCombo = nullptr;
    QComboBox *m_exerciseCombo = nullptr;
    QLabel *m_hintLabel = nullptr;
    QSpinBox *m_setSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
};

} // namespace gymtrack
