#include "RutinasWidget.h"

#include "RoutineCard.h"
#include "RoutineDialogs.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"

#include <QBoxLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

RutinasWidget::RutinasWidget(core::GymSession *session, QWidget *parent)
    : QWidget(parent)
    , m_session(session)
{
    setObjectName(QStringLiteral("mainBackground"));
    if (!m_session) {
        m_session = new core::GymSession(this);
    }
    connect(m_session, &core::GymSession::routinesChanged,
            this, &RutinasWidget::reloadRoutines);
    connect(m_session, &core::GymSession::exercisesChanged,
            this, &RutinasWidget::reloadRoutines);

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
                                     QStringLiteral("Selecciona los ejercicios uno a uno · guardado local en SQLite"),
                                     QStringLiteral("+ Nueva rutina"),
                                     QStringLiteral("plus"),
                                     content);
    connect(header->actionButton(), &QPushButton::clicked, this, &RutinasWidget::openNewRoutineDialog);
    layout->addWidget(header);
    auto *templates = new StyledButton(QStringLiteral("Importar plantillas Push / Pull / Legs"),
        QStringLiteral("plus"), QStringLiteral("ghostButton"), content, 16);
    connect(templates, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, QStringLiteral("Importar plantillas"),
            QStringLiteral("Se agregarán cuatro rutinas editables, sin historial ficticio. ¿Continuar?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
            if (!m_session->importRoutineTemplates()) {
                QMessageBox::warning(this, QStringLiteral("No se pudo importar"), m_session->lastError());
            }
        }
    });
    layout->addWidget(templates);

    auto *splitter = new QSplitter(Qt::Horizontal, content);
    splitter->setChildrenCollapsible(false);

    // --- Panel izquierdo: tarjetas de rutinas ---
    auto *leftPanel = new QFrame(splitter);
    leftPanel->setObjectName(QStringLiteral("panel"));
    m_cardsLayout = new QVBoxLayout(leftPanel);
    m_cardsLayout->setContentsMargins(16, 16, 16, 16);
    m_cardsLayout->setSpacing(12);

    auto *leftTitle = new QLabel(QStringLiteral("MIS RUTINAS"), leftPanel);
    leftTitle->setObjectName(QStringLiteral("navSectionLabel"));
    m_cardsLayout->addWidget(leftTitle);
    rebuildRoutineCards();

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
    connect(removeExercise, &QPushButton::clicked, this, &RutinasWidget::removeSelectedExercise);
    connect(editRoutine, &QPushButton::clicked, this, &RutinasWidget::openEditRoutineDialog);
    connect(deleteRoutine, &QPushButton::clicked, this, &RutinasWidget::deleteCurrentRoutine);
    connect(saveChanges, &QPushButton::clicked, this, &RutinasWidget::saveChanges);

    m_detailTable = new QTableWidget(rightPanel);
    theme::configureTable(m_detailTable,
                          {QStringLiteral("Ejercicio"), QStringLiteral("Grupo muscular"),
                           QStringLiteral("Series"), QStringLiteral("Repeticiones"),
                           QStringLiteral("Peso objetivo"), QStringLiteral("Acciones")},
                          44);
    rightLayout->addWidget(m_detailTable, 1);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setSizes({300, 900});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    layout->addWidget(splitter, 1);
    refreshDetail(0);
    return content;
}

void RutinasWidget::rebuildRoutineCards()
{
    if (!m_cardsLayout) {
        return;
    }
    qDeleteAll(m_routineCards);
    m_routineCards.clear();
    while (m_cardsLayout->count() > 1) delete m_cardsLayout->takeAt(1);
    m_presentations.clear();
    m_routineIds.clear();

    const QVector<core::Routine> &routines = m_session->routines();
    for (int i = 0; i < routines.size(); ++i) {
        const core::Routine &routine = routines.at(i);
        const core::RoutinePresentation presentation =
                core::RoutineCatalog::presentationFor(routine);

        auto *card = new RoutineCard(routine.name, routine.description,
                                     presentation.iconKey, m_cardsLayout->parentWidget(),
                                     presentation.accent, presentation.imagePath);
        m_routineCards.append(card);
        m_presentations.append(presentation);
        m_routineIds.append(routine.id);
        m_cardsLayout->addWidget(card);
        connect(card, &RoutineCard::clicked, this, [this, i]() { selectRoutine(i); });
    }
    m_cardsLayout->addStretch(1);

    if (m_currentIndex < 0 || m_currentIndex >= routines.size()) {
        m_currentIndex = routines.isEmpty() ? -1 : 0;
    }
    for (int i = 0; i < m_routineCards.size(); ++i) {
        m_routineCards.at(i)->setSelected(i == m_currentIndex);
    }
    refreshDetail(m_currentIndex);
}

void RutinasWidget::reloadRoutines()
{
    rebuildRoutineCards();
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

QString RutinasWidget::currentRoutineId() const
{
    return m_routineIds.value(m_currentIndex, QString());
}

bool RutinasWidget::persistRoutine(const core::Routine &routine)
{
    if (m_session->upsertRoutine(routine)) return true;
    QMessageBox::warning(this, QStringLiteral("No se pudo guardar"), m_session->lastError());
    return false;
}

const core::Routine *RutinasWidget::currentRoutine() const
{
    return m_session->findRoutine(currentRoutineId());
}

void RutinasWidget::refreshDetail(int index)
{
    if (index < 0 || !m_detailTable || !m_detailTitle || !m_detailDescription) {
        if (m_detailTitle) {
            m_detailTitle->setText(QStringLiteral("Sin rutina seleccionada"));
        }
        if (m_detailDescription) {
            m_detailDescription->clear();
        }
        if (m_detailTable) {
            m_detailTable->setRowCount(0);
        }
        return;
    }

    const core::Routine *routine = m_session->findRoutine(m_routineIds.value(index));
    if (!routine) {
        return;
    }
    m_currentIndex = index;
    m_detailTitle->setText(routine->name);
    m_detailDescription->setText(routine->description);

    m_detailTable->setRowCount(routine->exercises.size());
    for (int row = 0; row < routine->exercises.size(); ++row) {
        const core::RoutineExercise &config = routine->exercises.at(row);
        const core::Exercise *exercise = m_session->findExercise(config.exerciseId);
        const QString name = exercise ? exercise->name : config.exerciseId;
        const QString group = exercise
                ? core::muscleGroupLabel(exercise->muscleGroup)
                : QStringLiteral("—");

        m_detailTable->setItem(row, 0, new QTableWidgetItem(name));
        m_detailTable->setItem(row, 1, new QTableWidgetItem(group));
        m_detailTable->setItem(row, 2, new QTableWidgetItem(QString::number(config.sets)));
        m_detailTable->setItem(row, 3, new QTableWidgetItem(QString::number(config.reps)));
        m_detailTable->setItem(row, 4, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(config.weightKg, 0, 'f', 3)));
        m_detailTable->item(row, 0)->setData(Qt::UserRole, config.exerciseId);

        const auto actions = theme::makeTableActions(m_detailTable);
        const QString exerciseId = config.exerciseId;
        connect(actions.edit, &QPushButton::clicked, this, [this, exerciseId]() {
            editExerciseInRoutine(exerciseId);
        });
        connect(actions.remove, &QPushButton::clicked, this, [this, exerciseId]() {
            const core::Routine *target = currentRoutine();
            if (!target) {
                return;
            }
            auto updated = *target;
            core::RoutineBuilder::removeExercise(updated, exerciseId);
            persistRoutine(updated);
        });
        m_detailTable->setCellWidget(row, 5, actions.widget);
    }
}

void RutinasWidget::addExerciseFromConfig(const core::RoutineExercise &config)
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    auto updated = *routine;
    if (core::RoutineBuilder::addExercise(updated, config.exerciseId,
        config.sets, config.reps, config.weightKg, m_session->exercises())) {
        persistRoutine(updated);
    }
}

void RutinasWidget::editExerciseInRoutine(const QString &exerciseId)
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    const core::RoutineExercise *existing = nullptr;
    for (const core::RoutineExercise &item : routine->exercises) {
        if (item.exerciseId == exerciseId) {
            existing = &item;
            break;
        }
    }
    if (!existing) {
        return;
    }

    QStringList excludedIds;
    for (const core::RoutineExercise &item : routine->exercises) {
        if (item.exerciseId != exerciseId) {
            excludedIds.append(item.exerciseId);
        }
    }

    auto updated = *routine;
    ExerciseConfigDialog dialog(routine->category, excludedIds, existing, this, m_session->exercises());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    core::RoutineBuilder::updateExercise(updated, exerciseId,
                                         dialog.config().sets,
                                         dialog.config().reps,
                                         dialog.config().weightKg);
    persistRoutine(updated);
}

void RutinasWidget::openNewRoutineDialog()
{
    RoutineDialog dialog(false, this, m_session->exercises());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    core::Routine routine = dialog.routine();
    if (!persistRoutine(routine)) return;
    const int newIndex = m_session->indexOfRoutine(routine.id);
    if (newIndex >= 0) {
        selectRoutine(newIndex);
    }
}

void RutinasWidget::openEditRoutineDialog()
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    RoutineDialog dialog(*routine, this, m_session->exercises());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    core::Routine updated = dialog.routine();
    persistRoutine(updated);
}

void RutinasWidget::openExerciseConfigDialog()
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    QStringList excludedIds;
    for (const core::RoutineExercise &item : routine->exercises) {
        excludedIds.append(item.exerciseId);
    }

    ExerciseConfigDialog dialog(routine->category, excludedIds, nullptr, this, m_session->exercises());
    if (dialog.exec() == QDialog::Accepted) {
        addExerciseFromConfig(dialog.config());
    }
}

void RutinasWidget::removeSelectedExercise()
{
    const core::Routine *routine = currentRoutine();
    if (!routine || !m_detailTable || m_detailTable->currentRow() < 0) {
        theme::showDemoNotice(this, QStringLiteral("Selecciona un ejercicio de la tabla para quitarlo."));
        return;
    }
    const int row = m_detailTable->currentRow();
    QTableWidgetItem *nameItem = m_detailTable->item(row, 0);
    const QString exerciseId = nameItem ? nameItem->data(Qt::UserRole).toString() : QString();
    if (exerciseId.isEmpty()) {
        return;
    }
    auto updated = *routine;
    core::RoutineBuilder::removeExercise(updated, exerciseId);
    persistRoutine(updated);
}

void RutinasWidget::deleteCurrentRoutine()
{
    const QString id = currentRoutineId();
    if (id.isEmpty()) {
        return;
    }
    QMessageBox question(this);
    question.setWindowTitle(QStringLiteral("Eliminar rutina"));
    question.setText(QStringLiteral("¿Archivar esta rutina? Los entrenamientos anteriores se conservarán."));
    question.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    question.setDefaultButton(QMessageBox::No);
    if (question.exec() != QMessageBox::Yes) {
        return;
    }
    if (!m_session->removeRoutine(id)) {
        QMessageBox::warning(this, QStringLiteral("No se pudo archivar"), m_session->lastError());
    }
}

void RutinasWidget::saveChanges()
{
    QMessageBox::information(this, QStringLiteral("Guardado local"),
        QStringLiteral("Cada modificación se guarda automáticamente en SQLite al confirmarla."));
}

} // namespace gymtrack
