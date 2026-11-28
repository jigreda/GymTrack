#include "WorkoutDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/GymSession.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

namespace gymtrack {

WorkoutDialog::WorkoutDialog(core::GymSession *session, QWidget *parent, const core::Workout *existing)
    : QDialog(parent), m_editing(existing != nullptr), m_session(session)
{
    if (existing) m_workout = *existing;
    else m_workout.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(m_editing ? QStringLiteral("Editar entrenamiento") : QStringLiteral("Registrar entrenamiento"));
    setModal(true);
    resize(760, 760);
    buildUi();
    updateExerciseCombo();
    m_previousRoutineIndex = m_routineCombo->currentIndex();
    for (const auto &exercise : m_workout.exercises) {
        for (const auto &set : exercise.sets) appendRow(exercise.exerciseId, exercise.exerciseName, set);
    }
}

QString WorkoutDialog::selectedRoutineId() const
{
    return m_routineCombo->currentData().toString();
}

QString WorkoutDialog::selectedExerciseId() const
{
    return m_exerciseCombo->currentData().toString();
}

void WorkoutDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    auto *title = new QLabel(windowTitle(), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);
    auto *intro = new QLabel(QStringLiteral(
        "Agrega las series realizadas. Puedes editar sus valores en la tabla o quitar una fila antes de guardar."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);
    auto *form = new QFormLayout;
    m_dateEdit = new QDateEdit(m_workout.date, this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_routineCombo = new QComboBox(this);
    m_routineCombo->setObjectName(QStringLiteral("workoutRoutine"));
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
    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("workoutExercise"));
    m_setSpin = new QSpinBox(this);
    m_setSpin->setObjectName(QStringLiteral("workoutSetNumber"));
    m_setSpin->setRange(1, 100);
    m_repsSpin = new QSpinBox(this);
    m_repsSpin->setObjectName(QStringLiteral("workoutReps"));
    m_repsSpin->setRange(1, 1000);
    m_repsSpin->setValue(10);
    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("workoutWeight"));
    m_weightSpin->setRange(0, 500);
    m_weightSpin->setDecimals(3);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    form->addRow(QStringLiteral("Fecha"), m_dateEdit);
    form->addRow(QStringLiteral("Rutina"), m_routineCombo);
    form->addRow(QStringLiteral("Ejercicio"), m_exerciseCombo);
    form->addRow(QStringLiteral("Número de serie"), m_setSpin);
    form->addRow(QStringLiteral("Repeticiones"), m_repsSpin);
    form->addRow(QStringLiteral("Peso realizado"), m_weightSpin);
    root->addLayout(form);
    m_hintLabel = new QLabel(this);
    m_hintLabel->setWordWrap(true);
    m_hintLabel->setObjectName(QStringLiteral("workoutHint"));
    root->addWidget(m_hintLabel);

    auto *add = new StyledButton(QStringLiteral("Agregar serie"), QStringLiteral("plus"),
        QStringLiteral("ghostButton"), this);
    add->setObjectName(QStringLiteral("addWorkoutSet"));
    root->addWidget(add);
    m_setsTable = new QTableWidget(this);
    m_setsTable->setObjectName(QStringLiteral("workoutSets"));
    theme::configureTable(m_setsTable, {QStringLiteral("Ejercicio"), QStringLiteral("Serie"),
        QStringLiteral("Repeticiones"), QStringLiteral("Peso (kg)")}, 38);
    root->addWidget(m_setsTable, 1);
    auto *remove = new StyledButton(QStringLiteral("Quitar serie seleccionada"), QStringLiteral("trash"),
        QStringLiteral("dangerButton"), this);
    root->addWidget(remove);
    m_notesEdit = new QPlainTextEdit(m_workout.notes, this);
    m_notesEdit->setPlaceholderText(QStringLiteral("Notas del entrenamiento"));
    m_notesEdit->setMaximumHeight(70);
    root->addWidget(m_notesEdit);
    auto *buttons = new QHBoxLayout;
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"), QStringLiteral("close"),
        QStringLiteral("ghostButton"), this);
    auto *save = new StyledButton(QStringLiteral("Guardar entrenamiento"), QStringLiteral("save"),
        QStringLiteral("primaryButton"), this);
    save->setObjectName(QStringLiteral("saveWorkout"));
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(add, &QPushButton::clicked, this, &WorkoutDialog::addSet);
    connect(save, &QPushButton::clicked, this, &WorkoutDialog::saveWorkout);
    connect(remove, &QPushButton::clicked, this, [this]() {
        if (m_setsTable->currentRow() >= 0) m_setsTable->removeRow(m_setsTable->currentRow());
    });
    connect(m_routineCombo, &QComboBox::currentIndexChanged, this, [this]() {
        if (m_setsTable->rowCount() && QMessageBox::question(this,
            QStringLiteral("Cambiar rutina"), QStringLiteral("¿Descartar las series del borrador y cambiar de rutina?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            const QSignalBlocker blocker(m_routineCombo);
            m_routineCombo->setCurrentIndex(m_previousRoutineIndex);
            return;
        }
        m_previousRoutineIndex = m_routineCombo->currentIndex();
        m_setsTable->setRowCount(0);
        updateExerciseCombo();
    });
    connect(m_exerciseCombo, &QComboBox::currentIndexChanged, this, [this]() {
        int next = 1;
        for (int row = 0; row < m_setsTable->rowCount(); ++row) {
            if (m_setsTable->item(row, 0)->data(Qt::UserRole).toString() == selectedExerciseId()) {
                next = qMax(next, qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1))->value() + 1);
            }
        }
        m_setSpin->setValue(next);
    });
}

void WorkoutDialog::updateExerciseCombo()
{
    const QSignalBlocker blocker(m_exerciseCombo);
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
    m_exerciseCombo->setEnabled(m_exerciseCombo->count() > 0);
    m_setSpin->setValue(1);
    m_hintLabel->setText(m_exerciseCombo->count() ? QStringLiteral("Agrega al menos una serie a la tabla.")
        : QStringLiteral("Esta rutina no tiene ejercicios activos. Agrégalos desde Rutinas."));
}

void WorkoutDialog::appendRow(const QString &id, const QString &name, const core::WorkoutSet &set)
{
    const int row = m_setsTable->rowCount();
    m_setsTable->insertRow(row);
    auto *item = new QTableWidgetItem(name);
    item->setData(Qt::UserRole, id);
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
    weight->setValue(set.weightGrams / 1000.0);
    m_setsTable->setCellWidget(row, 1, number);
    m_setsTable->setCellWidget(row, 2, reps);
    m_setsTable->setCellWidget(row, 3, weight);
}

void WorkoutDialog::addSet()
{
    if (selectedExerciseId().isEmpty()) return;
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        if (m_setsTable->item(row, 0)->data(Qt::UserRole).toString() == selectedExerciseId()
            && qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1))->value() == m_setSpin->value()) {
            m_hintLabel->setText(QStringLiteral("Ese número de serie ya existe para el ejercicio. Edita la fila o elige otro número."));
            return;
        }
    }
    appendRow(selectedExerciseId(), m_exerciseCombo->currentText(),
        {m_setSpin->value(), m_repsSpin->value(), qRound64(m_weightSpin->value() * 1000)});
    m_setSpin->setValue(m_setSpin->value() + 1);
    m_hintLabel->setText(QStringLiteral("Serie añadida al borrador. Guarda para confirmar."));
}

void WorkoutDialog::saveWorkout()
{
    if (!m_session) return;
    auto workout = m_workout;
    workout.date = m_dateEdit->date();
    workout.routineId = selectedRoutineId();
    workout.notes = m_notesEdit->toPlainText().trimmed();
    workout.exercises.clear();
    for (int row = 0; row < m_setsTable->rowCount(); ++row) {
        const auto *item = m_setsTable->item(row, 0);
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
            qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 1))->value(),
            qobject_cast<QSpinBox *>(m_setsTable->cellWidget(row, 2))->value(),
            qRound64(qobject_cast<QDoubleSpinBox *>(m_setsTable->cellWidget(row, 3))->value() * 1000)});
    }
    if (!m_session->upsertWorkout(workout)) {
        m_hintLabel->setText(QStringLiteral("No se guardó: %1").arg(m_session->lastError()));
        return;
    }
    accept();
}

} // namespace gymtrack
