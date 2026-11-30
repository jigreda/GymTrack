#pragma once

#include <QDialog>
#include "core/ExerciseCatalog.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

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
    void updateValidationState();
    void centerOnParent();
    core::Exercise buildCandidate() const;

    core::GymSession *m_session = nullptr;
    core::Exercise m_exercise;
    bool m_editing = false;

    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
    QLabel *m_nameHint = nullptr;
    QLabel *m_validationLabel = nullptr;
    QPushButton *m_saveButton = nullptr;
};

} // namespace gymtrack
