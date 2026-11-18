#include "RutinasWidget.h"

#include "RoutineCard.h"
#include "RoutineDialogs.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVector>

namespace gymtrack {

namespace {
struct ExerciseRow {
    const char *name;
    const char *group;
    int sets;
    int reps;
    double weight;
};

struct RoutineInfo {
    const char *name;
    const char *description;
    QVector<ExerciseRow> exercises;
};

QVector<RoutineInfo> demoRoutines()
{
    return {
        {"Push",
         "Empuje de tren superior: pecho, hombros y tríceps.",
         {{"Press de banca", "Pecho", 3, 10, 60.0},
          {"Press inclinado", "Pecho", 3, 10, 40.0},
          {"Aperturas", "Pecho", 3, 12, 20.0}}},
        {"Pull",
         "Tracción de tren superior: espalda y bíceps.",
         {{"Dominadas", "Espalda", 4, 8, 0.0},
          {"Remo con barra", "Espalda", 3, 10, 50.0},
          {"Curl de bíceps", "Bíceps", 3, 12, 18.0}}},
        {"Legs",
         "Entrenamiento de piernas y glúteos.",
         {{"Sentadilla", "Piernas", 4, 10, 80.0},
          {"Peso muerto", "Piernas", 3, 6, 100.0},
          {"Extensiones", "Piernas", 3, 15, 30.0}}},
        {"Full Body",
         "Rutina completa para entrenar todo el cuerpo.",
         {{"Press de banca", "Pecho", 3, 10, 55.0},
          {"Sentadilla", "Piernas", 3, 12, 70.0},
          {"Remo con barra", "Espalda", 3, 10, 45.0}}},
    };
}
} // namespace

RutinasWidget::RutinasWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("mainBackground"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(buildContent());
    root->addWidget(scroll);
}

QWidget *RutinasWidget::buildContent()
{
    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("mainBackground"));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    auto *header = new SectionHeader(QStringLiteral("Mis rutinas"),
                                     QStringLiteral("Organiza y personaliza tus entrenamientos"),
                                     QStringLiteral("+ Nueva rutina"),
                                     QStringLiteral("plus"),
                                     content);
    connect(header->actionButton(), &QPushButton::clicked, this, &RutinasWidget::openNewRoutineDialog);
    layout->addWidget(header);

    auto *splitter = new QSplitter(Qt::Horizontal, content);
    splitter->setChildrenCollapsible(false);

    // --- Panel izquierdo: tarjetas de rutinas ---
    auto *leftPanel = new QFrame(splitter);
    leftPanel->setObjectName(QStringLiteral("panel"));
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(12);

    auto *leftTitle = new QLabel(QStringLiteral("MIS RUTINAS"), leftPanel);
    leftTitle->setObjectName(QStringLiteral("navSectionLabel"));
    leftLayout->addWidget(leftTitle);

    const QVector<RoutineInfo> routines = demoRoutines();
    const QString icons[] = {
        QStringLiteral("dumbbell"),
        QStringLiteral("activity"),
        QStringLiteral("bolt"),
        QStringLiteral("layers"),
    };
    const QString accents[] = {
        QStringLiteral("red"),
        QStringLiteral("orange"),
        QStringLiteral("red"),
        QStringLiteral("orange"),
    };
    const QString imagePaths[] = {
        QStringLiteral(":/images/routine-push.jpg"),
        QStringLiteral(":/images/routine-pull.jpg"),
        QStringLiteral(":/images/routine-legs.jpg"),
        QStringLiteral(":/images/hero-gym.jpg"),
    };

    for (int i = 0; i < routines.size(); ++i) {
        auto *card = new RoutineCard(QString::fromUtf8(routines.at(i).name),
                                     QString::fromUtf8(routines.at(i).description),
                                     icons[i],
                                     leftPanel,
                                     accents[i],
                                     imagePaths[i]);
        m_routineCards.append(card);
        leftLayout->addWidget(card);
        connect(card, &RoutineCard::clicked, this, [this, i]() { selectRoutine(i); });
    }
    leftLayout->addStretch(1);

    // --- Panel derecho: detalle ---
    auto *rightPanel = new QFrame(splitter);
    rightPanel->setObjectName(QStringLiteral("panel"));
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(20, 18, 20, 18);
    rightLayout->setSpacing(14);

    m_detailTitle = new QLabel(QStringLiteral("Push"), rightPanel);
    m_detailTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_detailDescription = new QLabel(rightPanel);
    m_detailDescription->setObjectName(QStringLiteral("sectionSubtitle"));
    m_detailDescription->setWordWrap(true);

    rightLayout->addWidget(m_detailTitle);
    rightLayout->addWidget(m_detailDescription);
    rightLayout->addWidget(theme::divider(rightPanel));

    auto *controls = new QHBoxLayout();
    controls->setSpacing(8);
    auto *addExercise = new StyledButton(QStringLiteral("Agregar ejercicio"),
                                         QStringLiteral("plus"), QStringLiteral("primaryButton"),
                                         rightPanel, 16);
    auto *removeExercise = new StyledButton(QStringLiteral("Quitar ejercicio"),
                                            QStringLiteral("close"), QStringLiteral("ghostButton"),
                                            rightPanel, 16);
    auto *editRoutine = new StyledButton(QStringLiteral("Editar rutina"),
                                         QStringLiteral("edit"), QStringLiteral("ghostButton"),
                                         rightPanel, 16);
    auto *deleteRoutine = new StyledButton(QStringLiteral("Eliminar rutina"),
                                           QStringLiteral("trash"), QStringLiteral("dangerButton"),
                                           rightPanel, 16);
    auto *saveChanges = new StyledButton(QStringLiteral("Guardar cambios"),
                                         QStringLiteral("save"), QStringLiteral("primaryButton"),
                                         rightPanel, 16);
    for (StyledButton *button : {addExercise, removeExercise, editRoutine, deleteRoutine, saveChanges}) {
        button->setMinimumHeight(32);
        controls->addWidget(button);
    }
    rightLayout->addLayout(controls);

    connect(addExercise, &QPushButton::clicked, this, &RutinasWidget::openExerciseConfigDialog);
    connect(editRoutine, &QPushButton::clicked, this, &RutinasWidget::openEditRoutineDialog);
    connect(removeExercise, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this, QStringLiteral("Quitar ejercicio: acción pendiente de implementación."));
    });
    connect(deleteRoutine, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this, QStringLiteral("Eliminar rutina: acción pendiente de implementación."));
    });
    connect(saveChanges, &QPushButton::clicked, this, [this]() {
        theme::showDemoNotice(this,
                              QStringLiteral("Los cambios no se guardaron. Esta pantalla es demostrativa."));
    });

    m_detailTable = new QTableWidget(rightPanel);
    theme::configureTable(m_detailTable,
                          {QStringLiteral("Ejercicio"), QStringLiteral("Grupo muscular"),
                           QStringLiteral("Series"), QStringLiteral("Repeticiones"),
                           QStringLiteral("Peso objetivo"), QStringLiteral("Acciones")},
                          38);
    rightLayout->addWidget(m_detailTable, 1);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setSizes({300, 900});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    layout->addWidget(splitter, 1);
    m_routineCards.value(0, nullptr)->setSelected(true);
    refreshDetail(0);
    return content;
}

void RutinasWidget::selectRoutine(int index)
{
    if (index < 0 || index >= m_routineCards.size()) {
        return;
    }
    m_currentIndex = index;
    for (int i = 0; i < m_routineCards.size(); ++i) {
        m_routineCards.at(i)->setSelected(i == index);
    }
    refreshDetail(index);
}

void RutinasWidget::refreshDetail(int index)
{
    const QVector<RoutineInfo> routines = demoRoutines();
    if (index < 0 || index >= routines.size() || !m_detailTable) {
        return;
    }

    const RoutineInfo &routine = routines.at(index);
    m_detailTitle->setText(QString::fromUtf8(routine.name));
    m_detailDescription->setText(QString::fromUtf8(routine.description));

    m_detailTable->setRowCount(routine.exercises.size());
    for (int row = 0; row < routine.exercises.size(); ++row) {
        const ExerciseRow &exercise = routine.exercises.at(row);
        m_detailTable->setItem(row, 0, new QTableWidgetItem(QString::fromUtf8(exercise.name)));
        m_detailTable->setItem(row, 1, new QTableWidgetItem(QString::fromUtf8(exercise.group)));
        m_detailTable->setItem(row, 2, new QTableWidgetItem(QString::number(exercise.sets)));
        m_detailTable->setItem(row, 3, new QTableWidgetItem(QString::number(exercise.reps)));
        m_detailTable->setItem(row, 4, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(exercise.weight, 0, 'f', 0)));

        const auto actions = theme::makeTableActions(m_detailTable);
        connect(actions.edit, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Editar ejercicio de rutina: pendiente."));
        });
        connect(actions.remove, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Quitar ejercicio de rutina: pendiente."));
        });
        m_detailTable->setCellWidget(row, 5, actions.widget);
    }
}

void RutinasWidget::openNewRoutineDialog()
{
    RoutineDialog dialog(false, this);
    dialog.exec();
}

void RutinasWidget::openEditRoutineDialog()
{
    RoutineDialog dialog(true, this);
    dialog.exec();
}

void RutinasWidget::openExerciseConfigDialog()
{
    ExerciseConfigDialog dialog(this);
    dialog.exec();
}

} // namespace gymtrack
