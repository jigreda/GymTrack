#pragma once

#include <QDialog>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;

namespace gymtrack {

/*
 * Formulario visual para agregar/editar ejercicios.
 * Los datos escritos no se persisten ni se envían a ninguna lógica de negocio.
 */
class ExerciseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExerciseDialog(QWidget *parent = nullptr);

private:
    void buildUi();

    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
};

} // namespace gymtrack
