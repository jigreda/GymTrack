#include "ExerciseDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/TrainingTypes.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace gymtrack {

ExerciseDialog::ExerciseDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Nuevo ejercicio · Demo"));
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

    auto *title = new QLabel(QStringLiteral("Nuevo ejercicio"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Formulario visual · los datos no se guardarán"), header);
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

    m_groupCombo = new QComboBox(this);
    m_groupCombo->setObjectName(QStringLiteral("formCombo"));
    m_groupCombo->addItems(core::muscleGroupLabels().mid(1));

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setObjectName(QStringLiteral("formCombo"));
    for (core::TrainingCategory category : {core::TrainingCategory::Push,
                                            core::TrainingCategory::Pull,
                                            core::TrainingCategory::Legs}) {
        m_categoryCombo->addItem(core::categoryLabel(category));
    }

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setObjectName(QStringLiteral("formText"));
    m_descriptionEdit->setFixedHeight(96);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Descripción breve del ejercicio"));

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
        theme::showDemoNotice(this,
                              QStringLiteral("Guardar ejercicio estará disponible cuando Wilber "
                                             "integre la lógica de negocio y SQLite."));
        accept();
    });
}

} // namespace gymtrack
