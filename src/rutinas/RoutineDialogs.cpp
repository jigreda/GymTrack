#include "RoutineDialogs.h"

#include "StyledButton.h"
#include "Theme.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QVBoxLayout>

namespace gymtrack {

RoutineDialog::RoutineDialog(bool editing, QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(editing ? QStringLiteral("Editar rutina · Demo")
                           : QStringLiteral("Nueva rutina · Demo"));
    setModal(true);
    resize(QSize(470, 350));
    buildUi(editing);
}

void RoutineDialog::buildUi(bool editing)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(18);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 14);
    headerLayout->setSpacing(3);

    auto *title = new QLabel(editing ? QStringLiteral("Editar información de rutina")
                                     : QStringLiteral("Crear nueva rutina"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Formulario visual · no modifica los datos mostrados"), header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("formInput"));
    m_nameEdit->setPlaceholderText(editing ? QStringLiteral("Push") : QStringLiteral("Ej.: Upper Body"));

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setObjectName(QStringLiteral("formText"));
    m_descriptionEdit->setFixedHeight(90);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Descripción de la rutina"));

    auto *nameLabel = new QLabel(QStringLiteral("Nombre de la rutina"), this);
    nameLabel->setObjectName(QStringLiteral("formLabel"));
    auto *descriptionLabel = new QLabel(QStringLiteral("Descripción"), this);
    descriptionLabel->setObjectName(QStringLiteral("formLabel"));

    form->addRow(nameLabel, m_nameEdit);
    form->addRow(descriptionLabel, m_descriptionEdit);
    root->addLayout(form);
    root->addStretch(1);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"), QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), this, 16);
    auto *save = new StyledButton(QStringLiteral("Guardar"), QStringLiteral("save"),
                                  QStringLiteral("primaryButton"), this, 16);
    cancel->setMinimumHeight(38);
    save->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this,
                              QStringLiteral("Guardar rutina estará disponible cuando Diego integre "
                                             "la lógica de negocio y SQLite."));
        accept();
    });
}

ExerciseConfigDialog::ExerciseConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Configurar ejercicio · Demo"));
    setModal(true);
    resize(QSize(460, 390));
    buildUi();
}

void ExerciseConfigDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(18);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 14);
    headerLayout->setSpacing(3);

    auto *title = new QLabel(QStringLiteral("Seleccionar ejercicio"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Series, repeticiones y peso objetivo (solo visual)"), header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("formCombo"));
    m_exerciseCombo->addItems({QStringLiteral("Press de banca"), QStringLiteral("Press inclinado"),
                               QStringLiteral("Aperturas"), QStringLiteral("Dominadas"),
                               QStringLiteral("Sentadilla"), QStringLiteral("Peso muerto")});

    m_setsSpin = new QSpinBox(this);
    m_setsSpin->setObjectName(QStringLiteral("formSpin"));
    m_setsSpin->setRange(1, 10);
    m_setsSpin->setValue(3);
    m_setsSpin->setSuffix(QStringLiteral(" series"));

    m_repsSpin = new QSpinBox(this);
    m_repsSpin->setObjectName(QStringLiteral("formSpin"));
    m_repsSpin->setRange(1, 50);
    m_repsSpin->setValue(10);
    m_repsSpin->setSuffix(QStringLiteral(" reps"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("formSpin"));
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setValue(40.0);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    auto *exerciseLabel = new QLabel(QStringLiteral("Ejercicio"), this);
    exerciseLabel->setObjectName(QStringLiteral("formLabel"));
    auto *setsLabel = new QLabel(QStringLiteral("Series"), this);
    setsLabel->setObjectName(QStringLiteral("formLabel"));
    auto *repsLabel = new QLabel(QStringLiteral("Repeticiones"), this);
    repsLabel->setObjectName(QStringLiteral("formLabel"));
    auto *weightLabel = new QLabel(QStringLiteral("Peso objetivo"), this);
    weightLabel->setObjectName(QStringLiteral("formLabel"));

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
    auto *add = new StyledButton(QStringLiteral("Agregar (demo)"), QStringLiteral("plus"),
                                 QStringLiteral("primaryButton"), this, 16);
    cancel->setMinimumHeight(38);
    add->setMinimumHeight(38);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(add);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(add, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this,
                              QStringLiteral("El ejercicio no se agregó: esta etapa es solo visual."));
        accept();
    });
}

} // namespace gymtrack
