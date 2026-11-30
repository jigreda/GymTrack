#include "WorkoutDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/GymSession.h"
#include "services/ProgressStatistics.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>
#include <QWidget>

namespace gymtrack {

namespace {

QFrame *makeInfoCard(const QString &title, QLabel *valueLabel, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("workoutInfoCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(4);
    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("cardSectionTitle"));
    valueLabel->setParent(card);
    valueLabel->setWordWrap(true);
    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    return card;
}

} // namespace

WorkoutDialog::WorkoutDialog(core::GymSession *session, QWidget *parent, const core::Workout *existing)
    : QDialog(parent), m_editing(existing != nullptr), m_session(session)
{
    if (existing) m_workout = *existing;
    else m_workout.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(m_editing ? QStringLiteral("Editar entrenamiento") : QStringLiteral("Registrar entrenamiento"));
    setModal(true);
    resize(860, 720);
    setMinimumSize(720, 560);
    buildUi();
    updateExerciseCombo();
    m_previousRoutineIndex = m_routineCombo->currentIndex();
    for (const auto &exercise : m_workout.exercises) {
        for (const auto &set : exercise.sets) appendRow(exercise.exerciseId, exercise.exerciseName, set);
    }
    refreshTargetAndPrevious();
    refreshSummary();
    refreshComparison();
    updateSaveState();
    centerOnParent();
}

QString WorkoutDialog::selectedRoutineId() const
{
    return m_routineCombo ? m_routineCombo->currentData().toString() : QString();
}

QString WorkoutDialog::selectedExerciseId() const
{
    return m_exerciseCombo ? m_exerciseCombo->currentData().toString() : QString();
}

void WorkoutDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("dialogContent"));
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(24, 22, 24, 20);
    contentLayout->setSpacing(14);

    auto *header = new QFrame(content);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 14);
    headerLayout->setSpacing(4);
    auto *title = new QLabel(windowTitle(), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("Registra tus series con contexto de la rutina y del último entrenamiento."),
        header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    contentLayout->addWidget(header);

    auto *infoLabel = new QLabel(QStringLiteral("Información general"), content);
    infoLabel->setObjectName(QStringLiteral("sectionTitle"));
    contentLayout->addWidget(infoLabel);

    // Create combos in required order: routine first, exercise second.
    m_routineCombo = new QComboBox(content);
    m_routineCombo->setObjectName(QStringLiteral("workoutRoutine"));
    m_exerciseCombo = new QComboBox(content);
    m_exerciseCombo->setObjectName(QStringLiteral("workoutExercise"));

    m_dateEdit = new QDateEdit(m_workout.date, content);
    m_dateEdit->setObjectName(QStringLiteral("formDate"));
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    if (m_session) {
        for (const auto &routine : m_session->routines()) m_routineCombo->addItem(routine.name, routine.id);
    }
    m_routineCombo->addItem(QStringLiteral("Entrenamiento libre"), QString());
    if (m_editing) {
        int index = m_routineCombo->findData(m_workout.routineId);
        if (index < 0) {
            m_routineCombo->addItem(m_workout.routineName + QStringLiteral(" (archivada)"), m_workout.routineId);
            index = m_routineCombo->count() - 1;
        }
        m_routineCombo->setCurrentIndex(index);
        m_routineCombo->setEnabled(false);
    }

    auto *generalGrid = new QGridLayout();
    generalGrid->setHorizontalSpacing(12);
    generalGrid->setVerticalSpacing(8);

    auto *dateLabel = new QLabel(QStringLiteral("Fecha"), content);
    dateLabel->setObjectName(QStringLiteral("formLabel"));
    auto *routineLabel = new QLabel(QStringLiteral("Rutina"), content);
    routineLabel->setObjectName(QStringLiteral("formLabel"));
    auto *exerciseLabel = new QLabel(QStringLiteral("Ejercicio"), content);
    exerciseLabel->setObjectName(QStringLiteral("formLabel"));

    generalGrid->addWidget(dateLabel, 0, 0);
    generalGrid->addWidget(routineLabel, 0, 1);
    generalGrid->addWidget(m_dateEdit, 1, 0);
    generalGrid->addWidget(m_routineCombo, 1, 1);
    generalGrid->addWidget(exerciseLabel, 2, 0, 1, 2);
    generalGrid->addWidget(m_exerciseCombo, 3, 0, 1, 2);
    generalGrid->setColumnStretch(0, 1);
    generalGrid->setColumnStretch(1, 1);
    contentLayout->addLayout(generalGrid);

    m_targetLabel = new QLabel(content);
    m_targetLabel->setObjectName(QStringLiteral("workoutTarget"));
    m_previousLabel = new QLabel(content);
    m_previousLabel->setObjectName(QStringLiteral("workoutPrevious"));
    m_comparisonLabel = new QLabel(content);
    m_comparisonLabel->setObjectName(QStringLiteral("comparisonDelta"));
    m_comparisonNoteLabel = new QLabel(
        QStringLiteral("Una variación no implica pérdida de fuerza."), content);
    m_comparisonNoteLabel->setObjectName(QStringLiteral("helperText"));
    m_comparisonNoteLabel->setWordWrap(true);

    auto *targetCard = makeInfoCard(QStringLiteral("Objetivo de la rutina"), m_targetLabel, content);
    auto *previousCard = makeInfoCard(QStringLiteral("Último entrenamiento del ejercicio"), m_previousLabel, content);
    static_cast<QVBoxLayout *>(previousCard->layout())->addWidget(m_comparisonLabel);
    static_cast<QVBoxLayout *>(previousCard->layout())->addWidget(m_comparisonNoteLabel);

    auto *cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(12);
    cardsRow->addWidget(targetCard, 1);
    cardsRow->addWidget(previousCard, 1);
    contentLayout->addLayout(cardsRow);

    m_hintLabel = new QLabel(content);
    m_hintLabel->setWordWrap(true);
    m_hintLabel->setObjectName(QStringLiteral("workoutHint"));
    contentLayout->addWidget(m_hintLabel);

    auto *inputsRow = new QHBoxLayout();
    inputsRow->setSpacing(10);

    m_setSpin = new QSpinBox(content);
    m_setSpin->setObjectName(QStringLiteral("workoutSetNumber"));
    m_setSpin->setRange(1, 100);
    m_repsSpin = new QSpinBox(content);
    m_repsSpin->setObjectName(QStringLiteral("workoutReps"));
    m_repsSpin->setRange(1, 1000);
    m_repsSpin->setValue(10);
    m_weightSpin = new QDoubleSpinBox(content);
    m_weightSpin->setObjectName(QStringLiteral("workoutWeight"));
    m_weightSpin->setRange(0, 500);
    m_weightSpin->setDecimals(3);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_setSpin->setToolTip(QStringLiteral("Número de serie para el ejercicio seleccionado"));
    m_repsSpin->setToolTip(QStringLiteral("Repeticiones realizadas en la serie"));
    m_weightSpin->setToolTip(QStringLiteral("Peso externo realizado en kilogramos"));
    for (QWidget *field : {static_cast<QWidget *>(m_setSpin),
                           static_cast<QWidget *>(m_repsSpin),
                           static_cast<QWidget *>(m_weightSpin)}) {
        field->setMinimumHeight(34);
    }

    auto addField = [content, inputsRow](const QString &labelText, QWidget *field) {
        auto *box = new QVBoxLayout();
        box->setSpacing(4);
        auto *label = new QLabel(labelText, content);
        label->setObjectName(QStringLiteral("formLabel"));
        box->addWidget(label);
        box->addWidget(field);
        inputsRow->addLayout(box, 1);
    };
    addField(QStringLiteral("Número de serie"), m_setSpin);
    addField(QStringLiteral("Repeticiones"), m_repsSpin);
    addField(QStringLiteral("Peso realizado"), m_weightSpin);
    contentLayout->addLayout(inputsRow);

    auto *setActionsRow = new QHBoxLayout();
    setActionsRow->setSpacing(10);
    auto *add = new StyledButton(QStringLiteral("Agregar serie"), QStringLiteral("plus"),
                                 QStringLiteral("addWorkoutSet"), content, 16);
    add->setObjectName(QStringLiteral("addWorkoutSet"));
    add->setMinimumHeight(38);
    m_copyPreviousButton = new StyledButton(QStringLiteral("Copiar última sesión"), QStringLiteral("layers"),
                                            QStringLiteral("ghostButton"), content, 16);
    m_copyPreviousButton->setObjectName(QStringLiteral("copyPreviousSets"));
    m_copyPreviousButton->setMinimumHeight(38);
    m_copyPreviousButton->setToolTip(QStringLiteral("Copia las series registradas en la última sesión de este ejercicio"));
    m_copyPreviousButton->setEnabled(false);
    setActionsRow->addWidget(add);
    setActionsRow->addWidget(m_copyPreviousButton);
    setActionsRow->addStretch(1);
    contentLayout->addLayout(setActionsRow);

    auto *setsTitle = new QLabel(QStringLiteral("Series del entrenamiento"), content);
    setsTitle->setObjectName(QStringLiteral("panelTitle"));
    contentLayout->addWidget(setsTitle);

    m_setsTable = new QTableWidget(content);
    m_setsTable->setObjectName(QStringLiteral("workoutSets"));
    theme::configureTable(m_setsTable, {QStringLiteral("Ejercicio"), QStringLiteral("Serie"),
                                        QStringLiteral("Repeticiones"), QStringLiteral("Peso (kg)"),
                                        QStringLiteral("Acciones")},
                          44);
    auto *setsHeader = m_setsTable->horizontalHeader();
    setsHeader->setSectionResizeMode(0, QHeaderView::Stretch);
    setsHeader->setSectionResizeMode(1, QHeaderView::Fixed);
    m_setsTable->setColumnWidth(1, 88);
    setsHeader->setSectionResizeMode(2, QHeaderView::Fixed);
    m_setsTable->setColumnWidth(2, 116);
    setsHeader->setSectionResizeMode(3, QHeaderView::Fixed);
    m_setsTable->setColumnWidth(3, 130);
    setsHeader->setSectionResizeMode(4, QHeaderView::Fixed);
    m_setsTable->setColumnWidth(4, 112);
    m_setsTable->setMinimumHeight(180);
    m_setsTable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    contentLayout->addWidget(m_setsTable);

    m_emptyStateLabel = new QLabel(
        QStringLiteral("Aún no hay series. Elige un ejercicio y pulsa «Agregar serie»."), content);
    m_emptyStateLabel->setObjectName(QStringLiteral("emptyStateLabel"));
    m_emptyStateLabel->setAlignment(Qt::AlignCenter);
    m_emptyStateLabel->setWordWrap(true);
    contentLayout->addWidget(m_emptyStateLabel);

    m_summaryLabel = new QLabel(content);
    m_summaryLabel->setObjectName(QStringLiteral("workoutSummary"));
    m_summaryLabel->setWordWrap(true);
    auto *summaryCard = makeInfoCard(QStringLiteral("Resumen antes de guardar"), m_summaryLabel, content);
    summaryCard->setObjectName(QStringLiteral("workoutSummaryCard"));
    contentLayout->addWidget(summaryCard);

    auto *notesLabel = new QLabel(QStringLiteral("Notas"), content);
    notesLabel->setObjectName(QStringLiteral("formLabel"));
    contentLayout->addWidget(notesLabel);
    m_notesEdit = new QPlainTextEdit(m_workout.notes, content);
    m_notesEdit->setObjectName(QStringLiteral("formText"));
    m_notesEdit->setPlaceholderText(QStringLiteral("Notas del entrenamiento"));
    m_notesEdit->setMaximumHeight(90);
    contentLayout->addWidget(m_notesEdit);

    contentLayout->addStretch(1);
    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    auto *buttonsBar = new QFrame(this);
    buttonsBar->setObjectName(QStringLiteral("dialogButtonsBar"));
    auto *buttons = new QHBoxLayout(buttonsBar);
    buttons->setContentsMargins(24, 12, 24, 16);
    buttons->setSpacing(10);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"), QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), buttonsBar, 16);
    m_saveButton = new StyledButton(QStringLiteral("Guardar entrenamiento"), QStringLiteral("save"),
                                    QStringLiteral("primaryButton"), buttonsBar, 16);
    m_saveButton->setObjectName(QStringLiteral("saveWorkout"));
    cancel->setMinimumHeight(38);
    m_saveButton->setMinimumHeight(38);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(m_saveButton);
    root->addWidget(buttonsBar);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(add, &QPushButton::clicked, this, &WorkoutDialog::addSet);
    connect(m_copyPreviousButton, &QPushButton::clicked, this, &WorkoutDialog::copyPreviousExerciseSets);
    connect(m_saveButton, &QPushButton::clicked, this, &WorkoutDialog::saveWorkout);
    connect(m_dateEdit, &QDateEdit::dateChanged, this, [this]() {
        refreshTargetAndPrevious(false);
        refreshComparison();
    });
    connect(m_routineCombo, &QComboBox::currentIndexChanged, this, [this]() {
        if (m_setsTable->rowCount() && QMessageBox::question(this,
                QStringLiteral("Cambiar rutina"),
                QStringLiteral("¿Descartar las series del borrador y cambiar de rutina?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            const QSignalBlocker blocker(m_routineCombo);
            m_routineCombo->setCurrentIndex(m_previousRoutineIndex);
            return;
        }
        m_previousRoutineIndex = m_routineCombo->currentIndex();
        m_setsTable->setRowCount(0);
        updateExerciseCombo();
        refreshSummary();
        refreshComparison();
        updateSaveState();
    });
    connect(m_exerciseCombo, &QComboBox::currentIndexChanged, this, [this]() {
        int next = 1;
        for (int row = 0; row < m_setsTable->rowCount(); ++row) {
            const auto *item = m_setsTable->item(row, 0);
            if (item && item->data(Qt::UserRole).toString() == selectedExerciseId()) {
                if (auto *spin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1)))
                    next = qMax(next, spin->value() + 1);
            }
        }
        m_setSpin->setValue(next);
        refreshTargetAndPrevious();
        refreshComparison();
    });
}

void WorkoutDialog::updateExerciseCombo()
{
    const QSignalBlocker blocker(m_exerciseCombo);
    const QString previousExerciseId = selectedExerciseId();
    m_exerciseCombo->clear();
    if (!m_session) return;
    const auto *routine = m_session->findRoutine(selectedRoutineId());
    if (selectedRoutineId().isEmpty()) {
        for (const auto &exercise : m_session->filterExercises()) m_exerciseCombo->addItem(exercise.name, exercise.id);
    } else if (routine) {
        for (const auto &config : routine->exercises) {
            const auto *exercise = m_session->findExercise(config.exerciseId);
            if (exercise && !exercise->archived) m_exerciseCombo->addItem(exercise->name, exercise->id);
        }
    }
    // Los ejercicios históricos siguen editables incluso si se quitaron de la rutina.
    if (m_editing) {
        for (const auto &exercise : m_workout.exercises) {
            if (m_exerciseCombo->findData(exercise.exerciseId) < 0) {
                m_exerciseCombo->addItem(exercise.exerciseName, exercise.exerciseId);
            }
        }
    }
    int index = m_exerciseCombo->findData(previousExerciseId);
    if (index >= 0) m_exerciseCombo->setCurrentIndex(index);
    m_exerciseCombo->setEnabled(m_exerciseCombo->count() > 0);

    int next = 1;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        if (item && item->data(Qt::UserRole).toString() == selectedExerciseId()) {
            if (auto *spin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1)))
                next = qMax(next, spin->value() + 1);
        }
    }
    m_setSpin->setValue(next);

    m_hintLabel->setText(m_exerciseCombo->count()
                             ? QStringLiteral("Agrega al menos una serie a la tabla.")
                             : QStringLiteral("Esta rutina no tiene ejercicios activos. Agrégalos desde Rutinas."));
    refreshTargetAndPrevious();
    refreshComparison();
    updateSaveState();
}

void WorkoutDialog::appendRow(const QString &id, const QString &name, const core::WorkoutSet &set)
{
    bool firstForExercise = true;
    for (int existing = 0; existing < m_setsTable->rowCount(); ++existing) {
        const auto *existingItem = m_setsTable->item(existing, 0);
        if (existingItem && existingItem->data(Qt::UserRole).toString() == id) {
            firstForExercise = false;
            break;
        }
    }

    const int row = m_setsTable->rowCount();
    m_setsTable->insertRow(row);

    auto *item = new QTableWidgetItem(name);
    item->setData(Qt::UserRole, id);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    if (firstForExercise) {
        QFont font = item->font();
        font.setBold(true);
        item->setFont(font);
        item->setBackground(theme::color::panel());
        item->setToolTip(QStringLiteral("Serie 1 de %1").arg(name));
    }
    m_setsTable->setItem(row, 0, item);

    auto *number = new QSpinBox(m_setsTable);
    number->setRange(1, 100);
    number->setValue(set.number);

    auto *reps = new QSpinBox(m_setsTable);
    reps->setRange(1, 1000);
    reps->setValue(set.reps);

    auto *weight = new QDoubleSpinBox(m_setsTable);
    weight->setDecimals(3);
    weight->setRange(0, 500);
    weight->setSingleStep(2.5);
    weight->setSuffix(QStringLiteral(" kg"));
    weight->setValue(set.weightGrams / 1000.0);

    m_setsTable->setCellWidget(row, 1, number);
    m_setsTable->setCellWidget(row, 2, reps);
    m_setsTable->setCellWidget(row, 3, weight);

    auto *removeButton = theme::actionButton(QStringLiteral("trash"), QStringLiteral("Quitar"), m_setsTable);
    auto *actionContainer = new QWidget(m_setsTable);
    auto *actionLayout = new QHBoxLayout(actionContainer);
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setAlignment(Qt::AlignCenter);
    actionLayout->addWidget(removeButton);
    m_setsTable->setCellWidget(row, 4, actionContainer);

    auto onChange = [this]() {
        refreshSummary();
        refreshComparison();
        updateSaveState();
    };
    connect(number, qOverload<int>(&QSpinBox::valueChanged), this, onChange);
    connect(reps, qOverload<int>(&QSpinBox::valueChanged), this, onChange);
    connect(weight, qOverload<double>(&QDoubleSpinBox::valueChanged), this, onChange);
    connect(removeButton, &QPushButton::clicked, this, [this, actionContainer]() {
        for (int r = 0; r < m_setsTable->rowCount(); ++r) {
            if (m_setsTable->cellWidget(r, 4) == actionContainer) {
                m_setsTable->removeRow(r);
                break;
            }
        }
        refreshSummary();
        refreshComparison();
        updateSaveState();
    });

    refreshSummary();
    refreshComparison();
    updateSaveState();
}

void WorkoutDialog::copyPreviousExerciseSets()
{
    if (!m_session || !m_exerciseCombo || m_exerciseCombo->currentIndex() < 0) {
        return;
    }
    const QString exerciseId = selectedExerciseId();
    const QString exerciseName = m_exerciseCombo->currentText();
    const auto previous = services::previousSessionForExercise(
        m_session->workouts(), exerciseId, m_dateEdit->date(), m_editing ? m_workout.id : QString());
    if (!previous.found) {
        return;
    }

    int nextSetNumber = 1;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *setSpin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1));
        if (item && setSpin && item->data(Qt::UserRole).toString() == exerciseId) {
            nextSetNumber = qMax(nextSetNumber, setSpin->value() + 1);
        }
    }

    bool copiedAny = false;
    for (const auto &exercise : previous.workout.exercises) {
        if (exercise.exerciseId != exerciseId) {
            continue;
        }
        for (const auto &set : exercise.sets) {
            if (nextSetNumber > 100) {
                break;
            }
            appendRow(exerciseId, exerciseName, {nextSetNumber++, set.reps, set.weightGrams});
            copiedAny = true;
        }
    }

    if (copiedAny) {
        m_setSpin->setValue(qMin(100, nextSetNumber));
        refreshSummary();
        refreshComparison();
        updateSaveState();
    }
}

void WorkoutDialog::addSet()
{
    if (selectedExerciseId().isEmpty()) return;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *numberSpin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1));
        if (item && numberSpin
            && item->data(Qt::UserRole).toString() == selectedExerciseId()
            && numberSpin->value() == m_setSpin->value()) {
            m_hintLabel->setText(QStringLiteral("Ese número de serie ya existe para el ejercicio. Edita la fila o elige otro número."));
            updateSaveState();
            return;
        }
    }
    appendRow(selectedExerciseId(), m_exerciseCombo->currentText(),
              {m_setSpin->value(), m_repsSpin->value(), qRound64(m_weightSpin->value() * 1000)});
    m_setSpin->setValue(m_setSpin->value() + 1);
    m_hintLabel->setText(QStringLiteral("Serie añadida al borrador. Guarda para confirmar."));
}

void WorkoutDialog::refreshSummary()
{
    QSet<QString> exercises;
    qint64 volume = 0;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *reps = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 2));
        auto *weight = qobject_cast<QDoubleSpinBox *>(m_setsTable->cellWidget(row, 3));
        if (!item || !reps || !weight) continue;
        exercises.insert(item->data(Qt::UserRole).toString());
        volume += static_cast<qint64>(reps->value()) * qRound64(weight->value() * 1000.0);
    }
    if (m_summaryLabel) {
        m_summaryLabel->setText(QStringLiteral("Ejercicios: %1 · Series: %2 · Volumen: %3 kg × reps")
                                    .arg(exercises.size())
                                    .arg(m_setsTable ? m_setsTable->rowCount() : 0)
                                    .arg(services::formatKg(volume)));
    }
    if (m_emptyStateLabel) m_emptyStateLabel->setVisible(!m_setsTable || m_setsTable->rowCount() == 0);
}

bool WorkoutDialog::hasDuplicateSetNumbers() const
{
    QSet<QString> seen;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *number = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1));
        if (!item || !number) continue;
        const QString key = item->data(Qt::UserRole).toString() + QStringLiteral("#")
            + QString::number(number->value());
        if (seen.contains(key)) return true;
        seen.insert(key);
    }
    return false;
}

void WorkoutDialog::updateSaveState()
{
    const bool hasRows = m_setsTable && m_setsTable->rowCount() > 0;
    const bool duplicates = hasDuplicateSetNumbers();
    if (m_saveButton) m_saveButton->setEnabled(hasRows && !duplicates);
    if (duplicates) {
        m_hintLabel->setText(QStringLiteral("Hay números de serie duplicados para el mismo ejercicio. Corrígelos antes de guardar."));
    } else if (!hasRows) {
        m_hintLabel->setText(QStringLiteral("Agrega al menos una serie a la tabla."));
    }
}

qint64 WorkoutDialog::draftMaxWeightGramsForExercise(const QString &exerciseId) const
{
    qint64 maxWeight = 0;
    if (!m_setsTable || exerciseId.isEmpty()) return maxWeight;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *weight = qobject_cast<QDoubleSpinBox *>(m_setsTable->cellWidget(row, 3));
        if (!item || !weight) continue;
        if (item->data(Qt::UserRole).toString() != exerciseId) continue;
        maxWeight = qMax(maxWeight, qRound64(weight->value() * 1000.0));
    }
    return maxWeight;
}

void WorkoutDialog::refreshTargetAndPrevious(bool applySuggestions)
{
    if (!m_targetLabel || !m_previousLabel) return;

    const QString exerciseId = selectedExerciseId();
    const QString routineId = selectedRoutineId();
    const core::RoutineExercise *targetConfig = nullptr;
    if (m_session && !routineId.isEmpty()) {
        if (const auto *routine = m_session->findRoutine(routineId)) {
            for (const auto &config : routine->exercises) {
                if (config.exerciseId == exerciseId) {
                    targetConfig = &config;
                    break;
                }
            }
        }
    }

    if (routineId.isEmpty() || !targetConfig) {
        m_targetLabel->setText(QStringLiteral("Entrenamiento libre: sin objetivo de rutina"));
    } else {
        m_targetLabel->setText(QStringLiteral("Objetivo: %1 series · %2 repeticiones · %3 kg")
                                   .arg(targetConfig->sets)
                                   .arg(targetConfig->reps)
                                   .arg(services::formatKg(qRound64(targetConfig->weightKg * 1000.0))));
        if (applySuggestions) {
            // Sugerencias iniciales del objetivo, sin modificar la rutina.
            m_repsSpin->setValue(qBound(m_repsSpin->minimum(), targetConfig->reps, m_repsSpin->maximum()));
            m_weightSpin->setValue(qBound(m_weightSpin->minimum(), targetConfig->weightKg, m_weightSpin->maximum()));
        }
    }

    if (!m_session || exerciseId.isEmpty()) {
        m_previousLabel->setText(QStringLiteral("Todavía no tienes registros para este ejercicio"));
        if (m_copyPreviousButton) m_copyPreviousButton->setEnabled(false);
        return;
    }

    const auto previous = services::previousSessionForExercise(
        m_session->workouts(), exerciseId, m_dateEdit->date(), m_editing ? m_workout.id : QString());
    if (!previous.found) {
        m_previousLabel->setText(QStringLiteral("Todavía no tienes registros para este ejercicio"));
        if (m_copyPreviousButton) m_copyPreviousButton->setEnabled(false);
        return;
    }
    if (m_copyPreviousButton) m_copyPreviousButton->setEnabled(true);

    int setCount = 0;
    QStringList reps;
    QStringList weights;
    for (const auto &exercise : previous.workout.exercises) {
        if (exercise.exerciseId != exerciseId) continue;
        for (const auto &set : exercise.sets) {
            ++setCount;
            reps << QString::number(set.reps);
            weights << services::formatKg(set.weightGrams) + QStringLiteral(" kg");
        }
    }
    const qint64 maxWeight = services::maximumWeightForExercise(previous.workout, exerciseId);
    m_previousLabel->setText(QStringLiteral("Fecha: %1\nSeries: %2\nReps: %3\nPesos: %4\nPeso máximo: %5 kg")
                                 .arg(previous.workout.date.toString(QStringLiteral("yyyy-MM-dd")))
                                 .arg(setCount)
                                 .arg(reps.isEmpty() ? QStringLiteral("-") : reps.join(QStringLiteral(", ")))
                                 .arg(weights.isEmpty() ? QStringLiteral("-") : weights.join(QStringLiteral(", ")))
                                 .arg(services::formatKg(maxWeight)));
}

void WorkoutDialog::refreshComparison()
{
    if (!m_comparisonLabel) return;
    const QString exerciseId = selectedExerciseId();
    if (!m_session || exerciseId.isEmpty()) {
        m_comparisonLabel->setText(QStringLiteral("Sin registros anteriores"));
        m_comparisonLabel->setProperty("trend", QStringLiteral("flat"));
        m_comparisonLabel->style()->unpolish(m_comparisonLabel);
        m_comparisonLabel->style()->polish(m_comparisonLabel);
        return;
    }

    const auto previous = services::previousSessionForExercise(
        m_session->workouts(), exerciseId, m_dateEdit->date(), m_editing ? m_workout.id : QString());
    if (!previous.found) {
        m_comparisonLabel->setText(QStringLiteral("Sin registros anteriores"));
        m_comparisonLabel->setProperty("trend", QStringLiteral("flat"));
        m_comparisonLabel->style()->unpolish(m_comparisonLabel);
        m_comparisonLabel->style()->polish(m_comparisonLabel);
        return;
    }

    const qint64 previousMax = services::maximumWeightForExercise(previous.workout, exerciseId);
    const qint64 draftMax = draftMaxWeightGramsForExercise(exerciseId);
    bool hasDraftSet = false;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        if (item && item->data(Qt::UserRole).toString() == exerciseId) {
            hasDraftSet = true;
            break;
        }
    }
    if (!hasDraftSet) {
        m_comparisonLabel->setText(QStringLiteral("Agrega una serie para comparar"));
        m_comparisonLabel->setProperty("trend", QStringLiteral("flat"));
        m_comparisonLabel->style()->unpolish(m_comparisonLabel);
        m_comparisonLabel->style()->polish(m_comparisonLabel);
        return;
    }

    QString trend = QStringLiteral("flat");
    QString text = QStringLiteral("Peso sin cambios");
    if (draftMax > previousMax) {
        trend = QStringLiteral("up");
        text = QStringLiteral("+%1 kg respecto a la sesión anterior").arg(services::formatKg(draftMax - previousMax));
    } else if (draftMax < previousMax) {
        trend = QStringLiteral("down");
        text = QStringLiteral("-%1 kg respecto a la sesión anterior").arg(services::formatKg(previousMax - draftMax));
    }
    m_comparisonLabel->setText(text);
    m_comparisonLabel->setProperty("trend", trend);
    m_comparisonLabel->style()->unpolish(m_comparisonLabel);
    m_comparisonLabel->style()->polish(m_comparisonLabel);
}

void WorkoutDialog::centerOnParent()
{
    QWidget *reference = parentWidget();
    const QRect available = reference ? reference->geometry()
                                      : (QGuiApplication::primaryScreen()
                                             ? QGuiApplication::primaryScreen()->availableGeometry()
                                             : QRect());
    if (available.isNull()) return;
    move(available.center() - QPoint(width() / 2, height() / 2));
}

void WorkoutDialog::saveWorkout()
{
    if (!m_session) return;
    if (!m_setsTable || m_setsTable->rowCount() == 0) {
        m_hintLabel->setText(QStringLiteral("Agrega al menos una serie a la tabla."));
        updateSaveState();
        return;
    }
    if (hasDuplicateSetNumbers()) {
        m_hintLabel->setText(QStringLiteral("Hay números de serie duplicados para el mismo ejercicio. Corrígelos antes de guardar."));
        updateSaveState();
        return;
    }

    auto workout = m_workout;
    workout.date = m_dateEdit->date();
    workout.routineId = selectedRoutineId();
    workout.notes = m_notesEdit->toPlainText().trimmed();
    workout.exercises.clear();
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
        auto *numberSpin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1));
        auto *repsSpin = qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 2));
        auto *weightSpin = qobject_cast<QDoubleSpinBox *>(m_setsTable->cellWidget(row, 3));
        if (!item || !numberSpin || !repsSpin || !weightSpin) continue;
        const QString id = item->data(Qt::UserRole).toString();
        int index = -1;
        for (int i = 0; i < workout.exercises.size(); ++i) {
            if (workout.exercises[i].exerciseId == id) { index = i; break; }
        }
        if (index < 0) {
            index = workout.exercises.size();
            workout.exercises.append(core::WorkoutExercise{id, item->text(), {}});
        }
        workout.exercises[index].sets.append({
            numberSpin->value(),
            repsSpin->value(),
            qRound64(weightSpin->value() * 1000.0)});
    }
    if (!m_session->upsertWorkout(workout)) {
        m_hintLabel->setText(QStringLiteral("No se guardó: %1").arg(m_session->lastError()));
        return;
    }
    accept();
}

} // namespace gymtrack
