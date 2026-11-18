#include "WorkoutDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

namespace gymtrack {

WorkoutDialog::WorkoutDialog(core::GymSession *session, QWidget *parent)
    : QDialog(parent)
    , m_session(session)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Registrar entrenamiento"));
    setModal(true);
    resize(QSize(520, 500));
    buildUi();
    updateExerciseCombo();
}

QString WorkoutDialog::selectedRoutineId() const
{
    return m_routineCombo && m_routineCombo->currentIndex() >= 0
            ? m_routineCombo->currentData().toString()
            : QString();
}

QString WorkoutDialog::selectedExerciseId() const
{
    return m_exerciseCombo && m_exerciseCombo->currentIndex() >= 0
            ? m_exerciseCombo->currentData().toString()
            : QString();
}

void WorkoutDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 10);
    headerLayout->setSpacing(3);
    auto *title = new QLabel(QStringLiteral("Registrar entrenamiento"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("Elige una rutina: solo aparecen sus ejercicios. Sin SQLite."), header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(11);

    m_dateEdit = new QDateEdit(this);
    m_dateEdit->setObjectName(QStringLiteral("formDate"));
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDate(QDate::currentDate());
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    m_routineCombo = new QComboBox(this);
    m_routineCombo->setObjectName(QStringLiteral("formCombo"));
    if (m_session) {
        const QVector<core::Routine> &routines = m_session->routines();
        for (const core::Routine &routine : routines) {
            m_routineCombo->addItem(routine.name, routine.id);
        }
    }

    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("formCombo"));
    connect(m_routineCombo, &QComboBox::currentIndexChanged,
            this, &WorkoutDialog::updateExerciseCombo);

    m_setSpin = new QSpinBox(this);
    m_setSpin->setObjectName(QStringLiteral("formSpin"));
    m_setSpin->setRange(1, 20);
    m_setSpin->setValue(3);

    m_repsSpin = new QSpinBox(this);
    m_repsSpin->setObjectName(QStringLiteral("formSpin"));
    m_repsSpin->setRange(1, 100);
    m_repsSpin->setValue(10);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("formSpin"));
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setValue(60.0);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    struct Field {
        const char *label;
        QWidget *widget;
    };
    const Field fields[] = {
        {"Fecha", m_dateEdit},
        {"Rutina", m_routineCombo},
        {"Ejercicio", m_exerciseCombo},
        {"Número de serie", m_setSpin},
        {"Repeticiones realizadas", m_repsSpin},
        {"Peso utilizado", m_weightSpin},
    };
    for (const Field &field : fields) {
        auto *label = new QLabel(QString::fromUtf8(field.label), this);
        label->setObjectName(QStringLiteral("formLabel"));
        form->addRow(label, field.widget);
    }
    root->addLayout(form);

    m_hintLabel = new QLabel(this);
    m_hintLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_hintLabel->setWordWrap(true);
    root->addWidget(m_hintLabel);
    root->addStretch(1);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *addSet = new StyledButton(QStringLiteral("Agregar serie"),
                                    QStringLiteral("plus"), QStringLiteral("ghostButton"),
                                    this, 16);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"),
                                    QStringLiteral("close"), QStringLiteral("ghostButton"),
                                    this, 16);
    auto *save = new StyledButton(QStringLiteral("Guardar entrenamiento"),
                                  QStringLiteral("save"), QStringLiteral("primaryButton"),
                                  this, 16);
    addSet->setMinimumHeight(38);
    cancel->setMinimumHeight(38);
    save->setMinimumHeight(38);
    buttons->addWidget(addSet);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(addSet, &QPushButton::clicked, this, [this]() {
        if (selectedExerciseId().isEmpty()) {
            theme::showDemoNotice(this,
                QStringLiteral("Esta rutina aún no tiene ejercicios. Agrégalos desde Rutinas."));
            return;
        }
        const core::Exercise *exercise = core::ExerciseCatalog::findById(selectedExerciseId());
        theme::showDemoNotice(this,
            QStringLiteral("Serie preparada para %1 de %2. No se almacena: SQLite pendiente.")
                .arg(exercise ? exercise->name : selectedExerciseId(),
                     m_routineCombo->currentText()));
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        if (selectedExerciseId().isEmpty()) {
            theme::showDemoNotice(this,
                QStringLiteral("No hay ejercicios en esta rutina. No se registró nada."));
            return;
        }
        const core::Exercise *exercise = core::ExerciseCatalog::findById(selectedExerciseId());
        theme::showDemoNotice(this,
            QStringLiteral("Datos listos: %1 · %2. No se guardan; SQLite pendiente.")
                .arg(m_routineCombo->currentText(),
                     exercise ? exercise->name : selectedExerciseId()));
        accept();
    });
}

void WorkoutDialog::updateExerciseCombo()
{
    if (!m_exerciseCombo || !m_routineCombo) {
        return;
    }
    m_exerciseCombo->clear();
    if (!m_session) {
        return;
    }

    const core::Routine *routine = m_session->findRoutine(selectedRoutineId());
    if (!routine || routine->exercises.isEmpty()) {
        m_exerciseCombo->setEnabled(false);
        if (m_hintLabel) {
            m_hintLabel->setText(QStringLiteral(
                "Esta rutina no tiene ejercicios seleccionados. No se agregará ninguno automáticamente."));
        }
        return;
    }

    for (const core::RoutineExercise &config : routine->exercises) {
        const core::Exercise *exercise = core::ExerciseCatalog::findById(config.exerciseId);
        if (exercise) {
            m_exerciseCombo->addItem(exercise->name, exercise->id);
        }
    }
    m_exerciseCombo->setEnabled(m_exerciseCombo->count() > 0);
    if (m_hintLabel) {
        m_hintLabel->setText(
            QStringLiteral("Solo los %1 ejercicios de esta rutina están disponibles para registrar.")
                .arg(m_exerciseCombo->count()));
    }
}

} // namespace gymtrack
