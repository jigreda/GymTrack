#pragma once

#include <QDialog>
#include "core/ExerciseCatalog.h"

class QComboBox;
class QLineEdit;
class QPlainTextEdit;

namespace gymtrack {
namespace core { class GymSession; }

/*
 * Formulario validado para agregar/editar ejercicios.
 */
class ExerciseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExerciseDialog(QWidget *parent = nullptr);
    ExerciseDialog(core::GymSession *session, QWidget *parent, const core::Exercise *existing = nullptr);
    core::Exercise exercise() const { return m_exercise; }

private:
    void buildUi();
    core::GymSession *m_session = nullptr;
    core::Exercise m_exercise;

    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
};

} // namespace gymtrack
