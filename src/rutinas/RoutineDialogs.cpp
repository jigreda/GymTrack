#include "RoutineDialogs.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <cmath>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QSpinBox>
#include <QVBoxLayout>

namespace gymtrack {
namespace {

QString exerciseDisplayName(const QString &exerciseId, const QVector<core::Exercise> &catalog)
{
    const core::Exercise *exercise = core::ExerciseCatalog::findById(exerciseId, catalog);
    return exercise ? exercise->name : exerciseId;
}

QString configSummary(const core::RoutineExercise &config, const QVector<core::Exercise> &catalog)
{
    return QStringLiteral("%1 · %2 x %3 · %4 kg")
            .arg(exerciseDisplayName(config.exerciseId, catalog))
            .arg(config.sets)
            .arg(config.reps)
            .arg(config.weightKg, 0, 'f', 3);
}

} // namespace

RoutineDialog::RoutineDialog(bool editing, QWidget *parent, const QVector<core::Exercise> &catalog)
    : QDialog(parent)
    , m_working(core::RoutineBuilder::createEmpty(QString(), QString(),
                                                  core::TrainingCategory::Push))
    , m_catalog(catalog)
{
    m_original = m_working;
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(editing ? QStringLiteral("Editar rutina") : QStringLiteral("Nueva rutina"));
    setModal(true);
    resize(QSize(920, 680));
    buildUi(editing);
}

RoutineDialog::RoutineDialog(const core::Routine &routine, QWidget *parent,
                             const QVector<core::Exercise> &catalog)
    : QDialog(parent)
    , m_working(routine)
    , m_catalog(catalog)
{
    m_original = routine;
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Editar rutina"));
    setModal(true);
    resize(QSize(920, 680));
    buildUi(true);
}

void RoutineDialog::buildUi(bool editing)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 10);
    headerLayout->setSpacing(3);
    auto *title = new QLabel(editing ? QStringLiteral("Editar rutina")
                                     : QStringLiteral("Crear nueva rutina"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("La categoría filtra las opciones; agrega ejercicios manualmente."),
        header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *requiredNote = new QLabel(QStringLiteral("* Campo obligatorio"), this);
    requiredNote->setObjectName(QStringLiteral("fieldHint"));
    root->addWidget(requiredNote);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("formInput"));
    m_nameEdit->setPlaceholderText(QStringLiteral("Ej.: Push A"));
    m_nameEdit->setText(m_working.name);

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setObjectName(QStringLiteral("formText"));
    m_descriptionEdit->setFixedHeight(58);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Descripción breve de la rutina"));
    m_descriptionEdit->setPlainText(m_working.description);

    auto *nameLabel = new QLabel(QStringLiteral("Nombre de la rutina *"), this);
    nameLabel->setObjectName(QStringLiteral("formLabel"));
    nameLabel->setToolTip(QStringLiteral("Campo obligatorio"));
    auto *descriptionLabel = new QLabel(QStringLiteral("Descripción"), this);
    descriptionLabel->setObjectName(QStringLiteral("formLabel"));
    form->addRow(nameLabel, m_nameEdit);
    form->addRow(descriptionLabel, m_descriptionEdit);
    root->addLayout(form);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    // --- Izquierda: catálogo disponible ---
    auto *availablePanel = new QFrame(splitter);
    availablePanel->setObjectName(QStringLiteral("panel"));
    auto *availableLayout = new QVBoxLayout(availablePanel);
    availableLayout->setContentsMargins(14, 14, 14, 14);
    availableLayout->setSpacing(10);

    auto *availableTitle = new QLabel(QStringLiteral("CATÁLOGO DISPONIBLE"), availablePanel);
    availableTitle->setObjectName(QStringLiteral("navSectionLabel"));
    availableLayout->addWidget(availableTitle);

    m_categoryGroup = new QButtonGroup(availablePanel);
    m_categoryGroup->setExclusive(true);
    auto *categoryRow = new QHBoxLayout();
    categoryRow->setSpacing(8);
    for (core::TrainingCategory category : {core::TrainingCategory::Push,
                                            core::TrainingCategory::Pull,
                                            core::TrainingCategory::Legs,
                                            core::TrainingCategory::FullBody}) {
        const int id = category == core::TrainingCategory::FullBody ? 4 : core::filterIndexFromCategory(category);
        auto *chip = new QPushButton(core::categoryLabel(category), availablePanel);
        chip->setObjectName(QStringLiteral("filterChip"));
        chip->setCheckable(true);
        chip->setChecked(m_working.category == category);
        chip->setMinimumHeight(30);
        m_categoryGroup->addButton(chip, id);
        categoryRow->addWidget(chip);
    }
    categoryRow->addStretch(1);
    availableLayout->addLayout(categoryRow);
    connect(m_categoryGroup, &QButtonGroup::idClicked, this, &RoutineDialog::changeCategory);

    m_availableSearch = new QLineEdit(availablePanel);
    m_availableSearch->setObjectName(QStringLiteral("formInput"));
    m_availableSearch->setPlaceholderText(QStringLiteral("Buscar ejercicio..."));
    availableLayout->addWidget(m_availableSearch);
    connect(m_availableSearch, &QLineEdit::textChanged, this,
            &RoutineDialog::rebuildAvailableList);

    m_availableList = new QListWidget(availablePanel);
    m_availableList->setObjectName(QStringLiteral("availableList"));
    m_availableList->setMinimumHeight(220);
    availableLayout->addWidget(m_availableList, 1);

    m_availableHint = new QLabel(availablePanel);
    m_availableHint->setObjectName(QStringLiteral("mutedLabel"));
    m_availableHint->setWordWrap(true);
    availableLayout->addWidget(m_availableHint);

    auto *addButton = new StyledButton(QStringLiteral("Agregar seleccionado  →"),
                                       QStringLiteral("plus"),
                                       QStringLiteral("primaryButton"),
                                       availablePanel, 16);
    addButton->setMinimumHeight(36);
    availableLayout->addWidget(addButton);
    connect(addButton, &QPushButton::clicked, this, &RoutineDialog::addSelectedExercise);

    // --- Derecha: rutina actual ---
    auto *selectedPanel = new QFrame(splitter);
    selectedPanel->setObjectName(QStringLiteral("panel"));
    auto *selectedLayout = new QVBoxLayout(selectedPanel);
    selectedLayout->setContentsMargins(14, 14, 14, 14);
    selectedLayout->setSpacing(10);

    auto *selectedTitle = new QLabel(QStringLiteral("RUTINA ACTUAL"), selectedPanel);
    selectedTitle->setObjectName(QStringLiteral("navSectionLabel"));
    selectedLayout->addWidget(selectedTitle);

    m_selectedList = new QListWidget(selectedPanel);
    m_selectedList->setObjectName(QStringLiteral("selectedList"));
    m_selectedList->setMinimumHeight(180);
    selectedLayout->addWidget(m_selectedList, 1);

    auto *paramsForm = new QFormLayout();
    paramsForm->setHorizontalSpacing(12);
    paramsForm->setVerticalSpacing(8);

    m_setsSpin = new QSpinBox(selectedPanel);
    m_setsSpin->setObjectName(QStringLiteral("formSpin"));
    m_setsSpin->setRange(1, 10);
    m_setsSpin->setSuffix(QStringLiteral(" series"));
    m_repsSpin = new QSpinBox(selectedPanel);
    m_repsSpin->setObjectName(QStringLiteral("formSpin"));
    m_repsSpin->setRange(1, 50);
    m_repsSpin->setSuffix(QStringLiteral(" reps"));
    m_weightSpin = new QDoubleSpinBox(selectedPanel);
    m_weightSpin->setObjectName(QStringLiteral("formSpin"));
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setDecimals(3);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    auto *setsLabel = new QLabel(QStringLiteral("Series"), selectedPanel);
    auto *repsLabel = new QLabel(QStringLiteral("Repeticiones"), selectedPanel);
    auto *weightLabel = new QLabel(QStringLiteral("Peso objetivo"), selectedPanel);
    for (QLabel *label : {setsLabel, repsLabel, weightLabel}) {
        label->setObjectName(QStringLiteral("formLabel"));
    }
    paramsForm->addRow(setsLabel, m_setsSpin);
    paramsForm->addRow(repsLabel, m_repsSpin);
    paramsForm->addRow(weightLabel, m_weightSpin);
    selectedLayout->addLayout(paramsForm);

    m_selectedHint = new QLabel(selectedPanel);
    m_selectedHint->setObjectName(QStringLiteral("mutedLabel"));
    m_selectedHint->setWordWrap(true);
    selectedLayout->addWidget(m_selectedHint);

    auto *rowButtons = new QHBoxLayout();
    rowButtons->setSpacing(8);
    auto *applyButton = new StyledButton(QStringLiteral("Aplicar parámetros"),
                                         QStringLiteral("save"),
                                         QStringLiteral("ghostButton"),
                                         selectedPanel, 15);
    auto *removeButton = new StyledButton(QStringLiteral("Quitar seleccionado"),
                                          QStringLiteral("trash"),
                                          QStringLiteral("dangerButton"),
                                          selectedPanel, 15);
    applyButton->setMinimumHeight(34);
    removeButton->setMinimumHeight(34);
    rowButtons->addWidget(applyButton);
    rowButtons->addWidget(removeButton);
    selectedLayout->addLayout(rowButtons);

    connect(applyButton, &QPushButton::clicked, this, [this]() {
        applyEditedParams();
        rebuildSelectedList();
        m_selectedHint->setText(QStringLiteral("Parámetros actualizados en la sesión."));
    });
    connect(removeButton, &QPushButton::clicked, this, &RoutineDialog::removeSelectedExercise);

    connect(m_selectedList, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem *current, QListWidgetItem *previous) {
                if (previous) {
                    const QString previousId = previous->data(Qt::UserRole).toString();
                    core::RoutineBuilder::updateExercise(m_working, previousId,
                                                         m_setsSpin->value(),
                                                         m_repsSpin->value(),
                                                         m_weightSpin->value());
                }
                Q_UNUSED(current)
                updateSelectedParams();
            });

    splitter->addWidget(availablePanel);
    splitter->addWidget(selectedPanel);
    splitter->setSizes({430, 430});
    root->addWidget(splitter, 1);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"), QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), this, 16);
    auto *save = new StyledButton(QStringLiteral("Guardar rutina"), QStringLiteral("save"),
                                  QStringLiteral("primaryButton"), this, 16);
    cancel->setMinimumHeight(38);
    save->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &RoutineDialog::confirmCancel);
    connect(save, &QPushButton::clicked, this, &RoutineDialog::saveRoutine);

    rebuildAvailableList();
    rebuildSelectedList();
}

void RoutineDialog::changeCategory(int id)
{
    const core::TrainingCategory newCategory = id == 4 ? core::TrainingCategory::FullBody : core::categoryFromFilterIndex(id);
    if ((!core::isPplCategory(newCategory) && newCategory != core::TrainingCategory::FullBody)
        || newCategory == m_working.category) {
        return;
    }

    QVector<core::RoutineExercise> kept;
    bool removedAny = false;
    for (const core::RoutineExercise &item : m_working.exercises) {
        const core::Exercise *exercise = core::ExerciseCatalog::findById(item.exerciseId, m_catalog);
        if (exercise && newCategory != core::TrainingCategory::FullBody && exercise->category != newCategory) {
            removedAny = true;
            continue;
        }
        kept.append(item);
    }

    if (removedAny) {
        QMessageBox question(this);
        question.setWindowTitle(QStringLiteral("Cambiar categoría"));
        question.setText(QStringLiteral(
            "Algunos ejercicios pertenecen a otra categoría. Se quitarán de esta rutina, "
            "pero seguirán disponibles en el catálogo. ¿Continuar?"));
        question.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        question.setDefaultButton(QMessageBox::No);
        if (question.exec() != QMessageBox::Yes) {
            const int previousId = m_working.category == core::TrainingCategory::FullBody ? 4
                : core::filterIndexFromCategory(m_working.category);
            if (QAbstractButton *button = m_categoryGroup->button(previousId)) {
                button->setChecked(true);
            }
            return;
        }
    }

    m_working.category = newCategory;
    m_working.exercises = kept;
    rebuildAvailableList();
    rebuildSelectedList();
    m_selectedHint->setText(QStringLiteral("Categoría actualizada a %1.")
                                .arg(core::categoryLabel(newCategory)));
}

void RoutineDialog::rebuildAvailableList()
{
    if (!m_availableList) {
        return;
    }
    const QVector<core::Exercise> exercises =
            core::RoutineBuilder::availableExercises(m_working, m_availableSearch->text(), m_catalog);

    const QSignalBlocker blocker(m_availableList);
    m_availableList->clear();
    for (const core::Exercise &exercise : exercises) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  ·  %2")
                .arg(exercise.name, core::muscleGroupLabel(exercise.muscleGroup)));
        item->setData(Qt::UserRole, exercise.id);
        item->setToolTip(QStringLiteral("%1 · %2")
                             .arg(core::categoryLabel(exercise.category), exercise.description));
        item->setForeground(theme::color::text());
        m_availableList->addItem(item);
    }
    if (m_availableList->count() > 0) {
        m_availableList->setCurrentRow(0);
    }
    if (m_availableHint) {
        m_availableHint->setText(
            QStringLiteral("%1 opciones para %2. Ninguna se agrega automáticamente.")
                .arg(exercises.size())
                .arg(core::categoryLabel(m_working.category)));
    }
}

void RoutineDialog::rebuildSelectedList()
{
    if (!m_selectedList) {
        return;
    }
    const QSignalBlocker blocker(m_selectedList);
    m_selectedList->clear();
    for (const core::RoutineExercise &config : m_working.exercises) {
        auto *item = new QListWidgetItem(configSummary(config, m_catalog));
        item->setData(Qt::UserRole, config.exerciseId);
        item->setForeground(theme::color::text());
        m_selectedList->addItem(item);
    }
    if (m_selectedList->count() > 0) {
        m_selectedList->setCurrentRow(0);
    } else if (m_selectedHint) {
        m_selectedHint->setText(QStringLiteral("Sin ejercicios agregados todavía."));
    }
    updateSelectedParams();
}

void RoutineDialog::applyEditedParams()
{
    const core::RoutineExercise config = currentConfig();
    if (config.exerciseId.isEmpty()) {
        return;
    }
    core::RoutineBuilder::updateExercise(m_working, config.exerciseId,
                                         m_setsSpin->value(),
                                         m_repsSpin->value(),
                                         m_weightSpin->value());
}

core::RoutineExercise RoutineDialog::currentConfig() const
{
    if (!m_selectedList || !m_selectedList->currentItem()) {
        return {};
    }
    const QString id = m_selectedList->currentItem()->data(Qt::UserRole).toString();
    for (const core::RoutineExercise &item : m_working.exercises) {
        if (item.exerciseId == id) {
            return item;
        }
    }
    return {};
}

void RoutineDialog::updateSelectedParams()
{
    const core::RoutineExercise config = currentConfig();
    const bool hasSelection = !config.exerciseId.isEmpty();
    if (m_setsSpin) {
        m_setsSpin->setValue(hasSelection ? config.sets : 3);
        m_setsSpin->setEnabled(hasSelection);
    }
    if (m_repsSpin) {
        m_repsSpin->setValue(hasSelection ? config.reps : 10);
        m_repsSpin->setEnabled(hasSelection);
    }
    if (m_weightSpin) {
        m_weightSpin->setValue(hasSelection ? config.weightKg : 40.0);
        m_weightSpin->setEnabled(hasSelection);
    }
    if (m_selectedHint && hasSelection) {
        m_selectedHint->setText(
            QStringLiteral("Editando %1. Los cambios se aplican al guardar o al aplicar parámetros.")
                .arg(exerciseDisplayName(config.exerciseId, m_catalog)));
    }
}

void RoutineDialog::addSelectedExercise()
{
    if (!m_availableList || !m_availableList->currentItem()) {
        m_availableHint->setText(QStringLiteral("Selecciona un ejercicio del catálogo antes de agregarlo."));
        return;
    }
    applyEditedParams();

    const QString id = m_availableList->currentItem()->data(Qt::UserRole).toString();
    if (!core::RoutineBuilder::addExercise(m_working, id, 3, 10, 40.0, m_catalog)) {
        m_availableHint->setText(QStringLiteral("Ese ejercicio ya está en la rutina o no corresponde a la categoría."));
        return;
    }

    rebuildAvailableList();
    rebuildSelectedList();
    m_selectedHint->setText(QStringLiteral("Agregado %1. Ajusta series, reps y peso.")
                                .arg(exerciseDisplayName(id, m_catalog)));
}

void RoutineDialog::removeSelectedExercise()
{
    if (!m_selectedList || !m_selectedList->currentItem()) {
        m_selectedHint->setText(QStringLiteral("Selecciona un ejercicio de la rutina para quitarlo."));
        return;
    }
    const QString id = m_selectedList->currentItem()->data(Qt::UserRole).toString();
    core::RoutineBuilder::removeExercise(m_working, id);
    rebuildAvailableList();
    rebuildSelectedList();
    m_selectedHint->setText(QStringLiteral("Se quitó %1 del catálogo de la rutina; sigue disponible globalmente.")
                                .arg(exerciseDisplayName(id, m_catalog)));
}

QString RoutineDialog::parameterValidationError() const
{
    for (const core::RoutineExercise &item : m_working.exercises) {
        const QString name = exerciseDisplayName(item.exerciseId, m_catalog);
        if (item.sets < 1 || item.sets > 10) {
            return QStringLiteral("Series inválidas en %1: usa un valor entre 1 y 10.")
                .arg(name);
        }
        if (item.reps < 1 || item.reps > 50) {
            return QStringLiteral("Repeticiones inválidas en %1: usa un valor entre 1 y 50.")
                .arg(name);
        }
        if (!std::isfinite(item.weightKg) || item.weightKg < 0.0 || item.weightKg > 500.0) {
            return QStringLiteral("Peso inválido en %1: usa un valor entre 0 y 500 kg.")
                .arg(name);
        }
    }
    if ((m_setsSpin && (m_setsSpin->value() < 1 || m_setsSpin->value() > 10))
        || (m_repsSpin && (m_repsSpin->value() < 1 || m_repsSpin->value() > 50))
        || (m_weightSpin && (!std::isfinite(m_weightSpin->value())
                             || m_weightSpin->value() < 0.0
                             || m_weightSpin->value() > 500.0))) {
        return QStringLiteral("Revisa los parámetros: series 1-10, repeticiones 1-50 y peso 0-500 kg.");
    }
    return {};
}

bool RoutineDialog::hasUnsavedChanges() const
{
    const QString currentName = m_nameEdit ? m_nameEdit->text().trimmed() : m_working.name;
    const QString currentDescription = m_descriptionEdit
        ? m_descriptionEdit->toPlainText().trimmed() : m_working.description;
    if (currentName != m_original.name
        || currentDescription != m_original.description
        || m_working.category != m_original.category
        || m_working.exercises.size() != m_original.exercises.size()) {
        return true;
    }
    for (int i = 0; i < m_working.exercises.size(); ++i) {
        if (!(m_working.exercises.at(i) == m_original.exercises.at(i))) {
            return true;
        }
    }
    return false;
}

void RoutineDialog::confirmCancel()
{
    if (hasUnsavedChanges()) {
        const auto answer = QMessageBox::question(
            this,
            QStringLiteral("Descartar cambios"),
            QStringLiteral("Hay cambios sin guardar en esta rutina. ¿Descartarlos y cerrar?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }
    }
    reject();
}

void RoutineDialog::saveRoutine()
{
    m_working.name = m_nameEdit->text().trimmed();
    m_working.description = m_descriptionEdit->toPlainText().trimmed();
    applyEditedParams();

    const QString paramError = parameterValidationError();
    if (!paramError.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Revisa los parámetros"), paramError);
        return;
    }
    const QString error = core::RoutineBuilder::validationError(m_working);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Revisa la rutina"), error);
        return;
    }
    accept();
}

// ---------------------------------------------------------------------------

ExerciseConfigDialog::ExerciseConfigDialog(QWidget *parent)
    : ExerciseConfigDialog(core::TrainingCategory::All, QStringList(), nullptr, parent)
{
}

ExerciseConfigDialog::ExerciseConfigDialog(core::TrainingCategory category,
                                           const QStringList &excludedIds,
                                           const core::RoutineExercise *existing,
                                           QWidget *parent, const QVector<core::Exercise> &catalog)
    : QDialog(parent)
    , m_category(category)
    , m_catalog(catalog)
    , m_excludedIds(excludedIds)
    , m_existing(existing)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(existing ? QStringLiteral("Editar ejercicio de rutina")
                            : QStringLiteral("Agregar ejercicio"));
    setModal(true);
    resize(QSize(480, 430));
    buildUi();
}

void ExerciseConfigDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 10);
    headerLayout->setSpacing(3);
    auto *title = new QLabel(m_existing ? QStringLiteral("Editar ejercicio de rutina")
                                        : QStringLiteral("Seleccionar ejercicio"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("Categoría %1 · solo se agrega el ejercicio elegido.")
            .arg(core::categoryLabel(m_category)), header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("formCombo"));
    QVector<core::Exercise> options = core::ExerciseCatalog::filter(m_category, {}, core::MuscleGroup::All, m_catalog);
    if (m_existing && m_excludedIds.indexOf(m_existing->exerciseId) < 0) {
        const auto *existingExercise = core::ExerciseCatalog::findById(m_existing->exerciseId, m_catalog);
        if (existingExercise && existingExercise->archived) options.prepend(*existingExercise);
    }
    for (const core::Exercise &exercise : options) {
        if (m_excludedIds.contains(exercise.id)
            && (!m_existing || m_existing->exerciseId != exercise.id)) {
            continue;
        }
        m_exerciseCombo->addItem(exercise.name, exercise.id);
    }

    m_setsSpin = new QSpinBox(this);
    m_setsSpin->setObjectName(QStringLiteral("formSpin"));
    m_setsSpin->setRange(1, 10);
    m_setsSpin->setValue(m_existing ? m_existing->sets : 3);
    m_setsSpin->setSuffix(QStringLiteral(" series"));

    m_repsSpin = new QSpinBox(this);
    m_repsSpin->setObjectName(QStringLiteral("formSpin"));
    m_repsSpin->setRange(1, 50);
    m_repsSpin->setValue(m_existing ? m_existing->reps : 10);
    m_repsSpin->setSuffix(QStringLiteral(" reps"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("formSpin"));
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setDecimals(3);
    m_weightSpin->setValue(m_existing ? m_existing->weightKg : 40.0);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    if (m_existing) {
        const int index = m_exerciseCombo->findData(m_existing->exerciseId);
        if (index >= 0) {
            m_exerciseCombo->setCurrentIndex(index);
        }
    }

    auto *exerciseLabel = new QLabel(QStringLiteral("Ejercicio"), this);
    auto *setsLabel = new QLabel(QStringLiteral("Series"), this);
    auto *repsLabel = new QLabel(QStringLiteral("Repeticiones"), this);
    auto *weightLabel = new QLabel(QStringLiteral("Peso objetivo"), this);
    for (QLabel *label : {exerciseLabel, setsLabel, repsLabel, weightLabel}) {
        label->setObjectName(QStringLiteral("formLabel"));
    }
    form->addRow(exerciseLabel, m_exerciseCombo);
    form->addRow(setsLabel, m_setsSpin);
    form->addRow(repsLabel, m_repsSpin);
    form->addRow(weightLabel, m_weightSpin);
    root->addLayout(form);
    root->addStretch(1);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"), QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), this, 16);
    auto *acceptButton = new StyledButton(m_existing ? QStringLiteral("Guardar cambios")
                                                     : QStringLiteral("Agregar"),
                                          QStringLiteral("plus"),
                                          QStringLiteral("primaryButton"), this, 16);
    acceptButton->setEnabled(m_exerciseCombo->count() > 0);
    if (m_exerciseCombo->count() == 0) {
        auto *emptyHint = new QLabel(
            QStringLiteral("No quedan ejercicios disponibles para esta categoría."), this);
        emptyHint->setObjectName(QStringLiteral("mutedLabel"));
        emptyHint->setWordWrap(true);
        root->addWidget(emptyHint);
    }
    cancel->setMinimumHeight(38);
    acceptButton->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(acceptButton);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(acceptButton, &QPushButton::clicked, this, [this]() {
        if (m_exerciseCombo->currentIndex() < 0) {
            return;
        }
        const QString id = m_exerciseCombo->currentData().toString().trimmed();
        if (id.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Revisa el ejercicio"),
                                 QStringLiteral("Selecciona un ejercicio válido."));
            return;
        }
        if (!core::ExerciseCatalog::findById(id, m_catalog)) {
            QMessageBox::warning(this, QStringLiteral("Revisa el ejercicio"),
                                 QStringLiteral("El ejercicio seleccionado no existe en el catálogo."));
            return;
        }
        if (m_setsSpin->value() < 1 || m_setsSpin->value() > 10
            || m_repsSpin->value() < 1 || m_repsSpin->value() > 50
            || !std::isfinite(m_weightSpin->value())
            || m_weightSpin->value() < 0.0 || m_weightSpin->value() > 500.0) {
            QMessageBox::warning(this, QStringLiteral("Revisa los parámetros"),
                                 QStringLiteral("Series 1-10, repeticiones 1-50 y peso 0-500 kg."));
            return;
        }
        m_config.exerciseId = id;
        m_config.sets = m_setsSpin->value();
        m_config.reps = m_repsSpin->value();
        m_config.weightKg = m_weightSpin->value();
        QDialog::accept();
    });
}

} // namespace gymtrack
