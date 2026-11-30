#pragma once

#include <QDialog>
#include <QStringList>

#include "core/RoutineModels.h"

class QButtonGroup;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QSpinBox;

namespace gymtrack {

/*
 * Constructor de rutinas: nombre/descripción, categoría PPL, catálogo
 * disponible a la izquierda y rutina actual a la derecha.
 * Todo ocurre en memoria; el guardado final lo aplica RutinasWidget.
 */
class RoutineDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RoutineDialog(bool editing = false, QWidget *parent = nullptr,
                           const QVector<core::Exercise> &catalog = core::ExerciseCatalog::all());
    explicit RoutineDialog(const core::Routine &routine, QWidget *parent = nullptr,
                           const QVector<core::Exercise> &catalog = core::ExerciseCatalog::all());

    core::Routine routine() const { return m_working; }

private slots:
    void changeCategory(int id);
    void addSelectedExercise();
    void removeSelectedExercise();
    void updateSelectedParams();
    void saveRoutine();
    void confirmCancel();

private:
    void buildUi(bool editing);
    bool hasUnsavedChanges() const;
    void rebuildAvailableList();
    void rebuildSelectedList();
    void applyEditedParams();
    core::RoutineExercise currentConfig() const;
    QString parameterValidationError() const;

    core::Routine m_working;
    core::Routine m_original;
    QVector<core::Exercise> m_catalog;
    QLineEdit *m_nameEdit = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
    QButtonGroup *m_categoryGroup = nullptr;
    QLineEdit *m_availableSearch = nullptr;
    QListWidget *m_availableList = nullptr;
    QListWidget *m_selectedList = nullptr;
    QLabel *m_availableHint = nullptr;
    QLabel *m_selectedHint = nullptr;
    QSpinBox *m_setsSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
};

/* Formulario de un ejercicio concreto dentro de una rutina. */
class ExerciseConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExerciseConfigDialog(QWidget *parent = nullptr);
    ExerciseConfigDialog(core::TrainingCategory category,
                         const QStringList &excludedIds,
                         const core::RoutineExercise *existing,
                         QWidget *parent = nullptr,
                         const QVector<core::Exercise> &catalog = core::ExerciseCatalog::all());

    core::RoutineExercise config() const { return m_config; }

private:
    void buildUi();

    core::TrainingCategory m_category = core::TrainingCategory::All;
    QVector<core::Exercise> m_catalog;
    QStringList m_excludedIds;
    const core::RoutineExercise *m_existing = nullptr;
    core::RoutineExercise m_config;
    QComboBox *m_exerciseCombo = nullptr;
    QSpinBox *m_setsSpin = nullptr;
    QSpinBox *m_repsSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
};

} // namespace gymtrack
