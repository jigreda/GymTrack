#include "ExerciseDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/TrainingTypes.h"
#include "core/GymSession.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QUuid>

namespace gymtrack {

ExerciseDialog::ExerciseDialog(QWidget *parent)
    : ExerciseDialog(nullptr, parent)
{
}

ExerciseDialog::ExerciseDialog(core::GymSession *session, QWidget *parent, const core::Exercise *existing)
    : QDialog(parent)
    , m_session(session)
    , m_editing(existing != nullptr)
{
    if (existing) m_exercise = *existing;
    else m_exercise.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(existing ? QStringLiteral("Editar ejercicio") : QStringLiteral("Nuevo ejercicio"));
    setModal(true);
    setMinimumSize(QSize(460, 420));
    resize(QSize(500, 460));
    buildUi();
    updateValidationState();
    centerOnParent();
}

void ExerciseDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(18);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 14);
    headerLayout->setSpacing(3);

    auto *title = new QLabel(windowTitle(), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Catálogo local · cambios guardados en SQLite"), header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("formInput"));
    m_nameEdit->setPlaceholderText(QStringLiteral("Ej.: Press de banca"));
    m_nameEdit->setText(m_exercise.name);
    m_nameEdit->setMaxLength(160);

    m_groupCombo = new QComboBox(this);
    m_groupCombo->setObjectName(QStringLiteral("formCombo"));
    m_groupCombo->addItems(core::muscleGroupLabels().mid(1));
    if (!m_exercise.name.isEmpty()) m_groupCombo->setCurrentText(core::muscleGroupLabel(m_exercise.muscleGroup));

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setObjectName(QStringLiteral("formCombo"));
    for (core::TrainingCategory category : {core::TrainingCategory::Push,
                                            core::TrainingCategory::Pull,
                                            core::TrainingCategory::Legs}) {
        m_categoryCombo->addItem(core::categoryLabel(category));
    }
    if (!m_exercise.name.isEmpty()) m_categoryCombo->setCurrentText(core::categoryLabel(m_exercise.category));

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setObjectName(QStringLiteral("formText"));
    m_descriptionEdit->setFixedHeight(96);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Descripción breve del ejercicio"));
    m_descriptionEdit->setPlainText(m_exercise.description);

    auto *nameLabel = new QLabel(QStringLiteral("Nombre del ejercicio"), this);
    nameLabel->setObjectName(QStringLiteral("formLabel"));
    auto *groupLabel = new QLabel(QStringLiteral("Grupo muscular"), this);
    groupLabel->setObjectName(QStringLiteral("formLabel"));
    auto *categoryLabel = new QLabel(QStringLiteral("Categoría PPL"), this);
    categoryLabel->setObjectName(QStringLiteral("formLabel"));
    auto *descriptionLabel = new QLabel(QStringLiteral("Descripción"), this);
    descriptionLabel->setObjectName(QStringLiteral("formLabel"));

    form->addRow(nameLabel, m_nameEdit);
    form->addRow(groupLabel, m_groupCombo);
    form->addRow(categoryLabel, m_categoryCombo);
    form->addRow(descriptionLabel, m_descriptionEdit);
    root->addLayout(form);

    m_validationLabel = new QLabel(this);
    m_validationLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_validationLabel->setWordWrap(true);
    root->addWidget(m_validationLabel);

    root->addStretch(1);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"),
                                    QStringLiteral("close"),
                                    QStringLiteral("ghostButton"),
                                    this,
                                    16);
    auto *save = new StyledButton(QStringLiteral("Guardar"),
                                  QStringLiteral("save"),
                                  QStringLiteral("primaryButton"),
                                  this,
                                  16);
    m_saveButton = save;
    cancel->setMinimumHeight(38);
    save->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(m_nameEdit, &QLineEdit::textChanged, this, [this]() { updateValidationState(); });
    connect(m_groupCombo, &QComboBox::currentIndexChanged, this, [this](int) { updateValidationState(); });
    connect(m_categoryCombo, &QComboBox::currentIndexChanged, this, [this](int) { updateValidationState(); });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        const core::Exercise candidate = buildCandidate();
        const QString error = core::ExerciseCatalog::validationError(candidate);
        if (!error.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Revisa el ejercicio"), error);
            return;
        }
        if (m_session && core::ExerciseCatalog::hasDuplicateActiveName(candidate, m_session->exercises())) {
            QMessageBox::warning(this,
                                 QStringLiteral("Nombre duplicado"),
                                 QStringLiteral("Ya existe un ejercicio activo con ese nombre."));
            return;
        }
        m_exercise = candidate;
        if (m_session && !m_session->upsertExercise(m_exercise)) {
            QMessageBox::warning(this, QStringLiteral("No se pudo guardar"), m_session->lastError());
            return;
        }
        accept();
    });
}

core::Exercise ExerciseDialog::buildCandidate() const
{
    core::Exercise candidate = m_exercise;
    candidate.name = m_nameEdit ? m_nameEdit->text().trimmed() : QString();
    candidate.description = m_descriptionEdit ? m_descriptionEdit->toPlainText().trimmed() : QString();
    candidate.muscleGroup = m_groupCombo
            ? core::muscleGroupFromLabel(m_groupCombo->currentText())
            : core::MuscleGroup::All;
    candidate.category = m_categoryCombo
            ? core::categoryFromLabel(m_categoryCombo->currentText())
            : core::TrainingCategory::All;
    return candidate;
}

void ExerciseDialog::updateValidationState()
{
    const core::Exercise candidate = buildCandidate();
    const QString error = core::ExerciseCatalog::validationError(candidate);
    const bool duplicate = m_session
            && core::ExerciseCatalog::hasDuplicateActiveName(candidate, m_session->exercises());

    if (m_saveButton) {
        m_saveButton->setEnabled(error.isEmpty() && !duplicate);
    }
    if (!m_validationLabel) {
        return;
    }

    if (!error.isEmpty()) {
        m_validationLabel->setText(error);
    } else if (duplicate) {
        m_validationLabel->setText(QStringLiteral("Ya existe un ejercicio activo con este nombre."));
    } else if (m_editing && m_session) {
        const core::ExerciseUsage usage = m_session->exerciseUsage(m_exercise.id);
        m_validationLabel->setText(
            QStringLiteral("Código %1 · usado en %2 rutina(s) y %3 entrenamiento(s).")
                .arg(core::ExerciseCatalog::displayCode(m_exercise.id))
                .arg(usage.routineCount)
                .arg(usage.workoutCount));
    } else {
        m_validationLabel->setText(QStringLiteral("Listo para guardar en el catálogo local."));
    }
}

void ExerciseDialog::centerOnParent()
{
    if (QWidget *parent = parentWidget()) {
        const QRect parentGeo = parent->window()->frameGeometry();
        move(parentGeo.center() - rect().center());
    }
}

} // namespace gymtrack
