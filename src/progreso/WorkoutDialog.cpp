#include "WorkoutDialog.h"

#include "StyledButton.h"
#include "Theme.h"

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

WorkoutDialog::WorkoutDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Registrar entrenamiento · Demo"));
    setModal(true);
    resize(QSize(500, 470));
    buildUi();
}

void WorkoutDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(18);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 14);
    headerLayout->setSpacing(3);

    auto *title = new QLabel(QStringLiteral("Registrar entrenamiento"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Completa los datos visuales · no se guarda información"), header);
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
    m_routineCombo->addItems({QStringLiteral("Push"), QStringLiteral("Pull"),
                              QStringLiteral("Legs"), QStringLiteral("Full Body")});

    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("formCombo"));
    m_exerciseCombo->addItems({QStringLiteral("Press de banca"), QStringLiteral("Dominadas"),
                               QStringLiteral("Sentadilla"), QStringLiteral("Press militar"),
                               QStringLiteral("Curl de bíceps")});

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
        auto *label = new QLabel(tr(field.label), this);
        label->setObjectName(QStringLiteral("formLabel"));
        form->addRow(label, field.widget);
    }
    root->addLayout(form);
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
        theme::showDemoNotice(this,
                              QStringLiteral("Serie agregada solo visualmente: no se almacena."));
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this,
                              QStringLiteral("Guardar entrenamiento estará disponible cuando Jaime "
                                             "integre la lógica de negocio y SQLite."));
        accept();
    });
}

} // namespace gymtrack
