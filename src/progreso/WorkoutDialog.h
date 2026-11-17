#pragma once

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QSpinBox;

namespace gymtrack {

/* Formulario visual para registrar entrenamientos (sin almacenamiento). */
class WorkoutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WorkoutDialog(QWidget *parent = nullptr);

private:
    void buildUi();

    QDateEdit *m_dateEdit = nullptr;
    QComboBox *m_routineCombo = nullptr;
    QComboBox *m_exerciseCombo = nullptr;
    QSpinBox *m_setSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
};

} // namespace gymtrack
