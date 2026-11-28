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
{
    if (existing) m_exercise = *existing;
    else m_exercise.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(existing ? QStringLiteral("Editar ejercicio") : QStringLiteral("Nuevo ejercicio"));
    setModal(true);
    resize(QSize(480, 430));
    buildUi();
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
    cancel->setMinimumHeight(38);
    save->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        m_exercise.name = m_nameEdit->text().trimmed();
        m_exercise.description = m_descriptionEdit->toPlainText().trimmed();
        m_exercise.muscleGroup = core::muscleGroupFromLabel(m_groupCombo->currentText());
        m_exercise.category = core::categoryFromLabel(m_categoryCombo->currentText());
        if (m_exercise.name.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Revisa el ejercicio"), QStringLiteral("Escribe un nombre."));
            return;
        }
        if (m_session && !m_session->upsertExercise(m_exercise)) {
            QMessageBox::warning(this, QStringLiteral("No se pudo guardar"), m_session->lastError());
            return;
        }
        accept();
    });
}

} // namespace gymtrack
