#pragma once

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

namespace gymtrack {

/* Formulario visual para crear o editar la información de una rutina. */
class RoutineDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RoutineDialog(bool editing = false, QWidget *parent = nullptr);

private:
    void buildUi(bool editing);

    QLineEdit *m_nameEdit = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
};

/* Formulario visual para seleccionar ejercicio y configurar serie/reps/peso. */
class ExerciseConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExerciseConfigDialog(QWidget *parent = nullptr);

private:
    void buildUi();

    QComboBox *m_exerciseCombo = nullptr;
    QSpinBox *m_setsSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
};

} // namespace gymtrack
