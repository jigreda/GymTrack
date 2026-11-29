#pragma once

#include <QDialog>
#include <QString>
#include "core/WorkoutModels.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace gymtrack {
namespace core {
class GymSession;
}

/* Borrador multiejercicio/multiserie; solo se persiste al guardar. */
class WorkoutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WorkoutDialog(core::GymSession *session, QWidget *parent = nullptr,
                           const core::Workout *existing = nullptr);

    QString selectedRoutineId() const;
    QString selectedExerciseId() const;

private slots:
    void updateExerciseCombo();

private:
    void buildUi();
    void addSet();
    void copyPreviousExerciseSets();
    void appendRow(const QString &exerciseId, const QString &name, const core::WorkoutSet &set);
    void saveWorkout();
    void refreshSummary();
    void refreshComparison();
    void refreshTargetAndPrevious(bool applySuggestions = true);
    void updateSaveState();
    bool hasDuplicateSetNumbers() const;
    qint64 draftMaxWeightGramsForExercise(const QString &exerciseId) const;
    void centerOnParent();

    core::Workout m_workout;
    bool m_editing = false;
    int m_previousRoutineIndex = 0;
    QTableWidget *m_setsTable = nullptr;
    QPlainTextEdit *m_notesEdit = nullptr;

    core::GymSession *m_session = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QComboBox *m_routineCombo = nullptr;
    QComboBox *m_exerciseCombo = nullptr;
    QLabel *m_hintLabel = nullptr;
    QSpinBox *m_setSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;

    QLabel *m_targetLabel = nullptr;
    QLabel *m_previousLabel = nullptr;
    QLabel *m_comparisonLabel = nullptr;
    QLabel *m_comparisonNoteLabel = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_emptyStateLabel = nullptr;
    QPushButton *m_copyPreviousButton = nullptr;
    QPushButton *m_saveButton = nullptr;
};

} // namespace gymtrack
