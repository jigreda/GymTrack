#include "RutinasWidget.h"

#include "RoutineCard.h"
#include "RoutineDialogs.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"

#include <QBoxLayout>
#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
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

    // --- Panel izquierdo: búsqueda, filtros y tarjetas de rutinas ---
    auto *leftPanel = new QFrame(splitter);
    leftPanel->setObjectName(QStringLiteral("panel"));
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(12);

    auto *leftTitle = new QLabel(QStringLiteral("1 · MIS RUTINAS"), leftPanel);
    leftTitle->setObjectName(QStringLiteral("navSectionLabel"));
    leftLayout->addWidget(leftTitle);

    auto *flowHint = new QLabel(
        QStringLiteral("Selecciona una rutina y elige los ejercicios uno a uno."), leftPanel);
    flowHint->setObjectName(QStringLiteral("routineFlowHint"));
    flowHint->setWordWrap(true);
    leftLayout->addWidget(flowHint);

    m_searchEdit = new QLineEdit(leftPanel);
    m_searchEdit->setObjectName(QStringLiteral("formInput"));
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar rutina..."));
    m_searchEdit->setClearButtonEnabled(true);
    leftLayout->addWidget(m_searchEdit);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        rebuildRoutineCards();
    });

    m_filterGroup = new QButtonGroup(leftPanel);
    m_filterGroup->setExclusive(true);
    auto *filterRow = new QHBoxLayout();
    filterRow->setSpacing(6);
    const QStringList filterLabels = {
        QStringLiteral("Todas"),
        core::categoryLabel(core::TrainingCategory::Push),
        core::categoryLabel(core::TrainingCategory::Pull),
        core::categoryLabel(core::TrainingCategory::Legs),
        QStringLiteral("Mixtas"),
    };
    for (int id = 0; id < filterLabels.size(); ++id) {
        auto *chip = new QPushButton(filterLabels.at(id), leftPanel);
        chip->setObjectName(QStringLiteral("filterChip"));
        chip->setCheckable(true);
        chip->setChecked(id == 0);
        chip->setMinimumHeight(28);
        m_filterGroup->addButton(chip, id);
        filterRow->addWidget(chip);
    }
    filterRow->addStretch(1);
    leftLayout->addLayout(filterRow);
    connect(m_filterGroup, &QButtonGroup::idClicked, this, [this](int) {
        rebuildRoutineCards();
    });

    // Contenedor exclusivo de tarjetas: los filtros no se destruyen al reconstruir.
    auto *cardsContainer = new QWidget(leftPanel);
    m_cardsLayout = new QVBoxLayout(cardsContainer);
    m_cardsLayout->setContentsMargins(0, 0, 0, 0);
    m_cardsLayout->setSpacing(12);
    leftLayout->addWidget(cardsContainer, 1);

    rebuildRoutineCards();

    // --- Panel derecho: detalle ---
    auto *rightPanel = new QFrame(splitter);
    rightPanel->setObjectName(QStringLiteral("panel"));
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(20, 18, 20, 18);
    rightLayout->setSpacing(14);

    auto *rightTitle = new QLabel(QStringLiteral("2 · RUTINA ACTUAL"), rightPanel);
    rightTitle->setObjectName(QStringLiteral("navSectionLabel"));
    rightLayout->addWidget(rightTitle);

    m_detailTitle = new QLabel(QStringLiteral("Push"), rightPanel);
    m_detailTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_detailDescription = new QLabel(rightPanel);
    m_detailDescription->setObjectName(QStringLiteral("sectionSubtitle"));
    m_detailDescription->setWordWrap(true);

    rightLayout->addWidget(m_detailTitle);
    rightLayout->addWidget(m_detailDescription);
    rightLayout->addWidget(theme::divider(rightPanel));

    auto *primaryActions = new QHBoxLayout();
    primaryActions->setSpacing(8);
    auto *manageActions = new QHBoxLayout();
    manageActions->setSpacing(8);
    auto *addExercise = new StyledButton(QStringLiteral("Agregar ejercicio"),
                                          QStringLiteral("plus"), QStringLiteral("primaryButton"),
                                          rightPanel, 16);
    auto *removeExercise = new StyledButton(QStringLiteral("Quitar ejercicio"),
                                             QStringLiteral("close"), QStringLiteral("ghostButton"),
                                             rightPanel, 16);
    auto *duplicateRoutine = new StyledButton(QStringLiteral("Duplicar rutina"),
                                              QStringLiteral("layers"), QStringLiteral("ghostButton"),
                                              rightPanel, 16);
    duplicateRoutine->setObjectName(QStringLiteral("routineDuplicate"));
    auto *moveUp = new StyledButton(QStringLiteral("Subir"),
                                    QStringLiteral("activity"), QStringLiteral("ghostButton"),
                                    rightPanel, 16);
    moveUp->setObjectName(QStringLiteral("routineMoveUp"));
    auto *moveDown = new StyledButton(QStringLiteral("Bajar"),
                                      QStringLiteral("chevron-down"), QStringLiteral("ghostButton"),
                                      rightPanel, 16);
    moveDown->setObjectName(QStringLiteral("routineMoveDown"));
    auto *editRoutine = new StyledButton(QStringLiteral("Editar rutina"),
                                          QStringLiteral("edit"), QStringLiteral("ghostButton"),
                                          rightPanel, 16);
    auto *deleteRoutine = new StyledButton(QStringLiteral("Eliminar rutina"),
                                            QStringLiteral("trash"), QStringLiteral("dangerButton"),
                                            rightPanel, 16);
    for (StyledButton *button : {addExercise, removeExercise, duplicateRoutine,
                                 moveUp, moveDown, editRoutine, deleteRoutine}) {
        button->setMinimumHeight(34);
    }
    primaryActions->addWidget(addExercise);
    primaryActions->addWidget(removeExercise);
    primaryActions->addStretch(1);

    manageActions->addWidget(moveUp);
    manageActions->addWidget(moveDown);
    manageActions->addWidget(duplicateRoutine);
    manageActions->addWidget(editRoutine);
    manageActions->addWidget(deleteRoutine);
    manageActions->addStretch(1);

    rightLayout->addLayout(primaryActions);
    rightLayout->addLayout(manageActions);

    m_autoSaveIndicator = new QLabel(QStringLiteral("Guardado automático activado"), rightPanel);
    m_autoSaveIndicator->setObjectName(QStringLiteral("autoSaveIndicator"));
    rightLayout->addWidget(m_autoSaveIndicator);

    connect(addExercise, &QPushButton::clicked, this, &RutinasWidget::openExerciseConfigDialog);
    connect(removeExercise, &QPushButton::clicked, this, &RutinasWidget::removeSelectedExercise);
    connect(duplicateRoutine, &QPushButton::clicked, this, &RutinasWidget::duplicateCurrentRoutine);
    connect(moveUp, &QPushButton::clicked, this, &RutinasWidget::moveSelectedExerciseUp);
    connect(moveDown, &QPushButton::clicked, this, &RutinasWidget::moveSelectedExerciseDown);
    connect(editRoutine, &QPushButton::clicked, this, &RutinasWidget::openEditRoutineDialog);
    connect(deleteRoutine, &QPushButton::clicked, this, &RutinasWidget::deleteCurrentRoutine);

    auto *tableTitleRow = new QHBoxLayout();
    auto *tableTitle = new QLabel(QStringLiteral("Ejercicios de esta rutina"), rightPanel);
    tableTitle->setObjectName(QStringLiteral("panelTitle"));
    m_selectedIndicator = new QLabel(QStringLiteral("Ningún ejercicio seleccionado"), rightPanel);
    m_selectedIndicator->setObjectName(QStringLiteral("selectedExerciseIndicator"));
    tableTitleRow->addWidget(tableTitle);
    tableTitleRow->addStretch(1);
    tableTitleRow->addWidget(m_selectedIndicator);
    rightLayout->addLayout(tableTitleRow);

    m_detailTable = new QTableWidget(rightPanel);
    theme::configureTable(m_detailTable,
                           {QStringLiteral("Ejercicio"), QStringLiteral("Grupo muscular"),
                            QStringLiteral("Series"), QStringLiteral("Repeticiones"),
                            QStringLiteral("Peso objetivo"), QStringLiteral("Acciones")},
                           44);
    if (m_detailTable->horizontalHeaderItem(2)) {
        m_detailTable->horizontalHeaderItem(2)->setToolTip(QStringLiteral("Series planificadas por ejercicio"));
    }
    if (m_detailTable->horizontalHeaderItem(3)) {
        m_detailTable->horizontalHeaderItem(3)->setToolTip(QStringLiteral("Repeticiones objetivo por serie"));
    }
    if (m_detailTable->horizontalHeaderItem(4)) {
        m_detailTable->horizontalHeaderItem(4)->setToolTip(QStringLiteral("Carga objetivo en kilogramos"));
    }
    rightLayout->addWidget(m_detailTable, 1);
    connect(m_detailTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) { rememberSelectedExercise(row); });

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setSizes({300, 900});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    layout->addWidget(splitter, 1);
    refreshDetail();
    return content;
}

void RutinasWidget::rebuildRoutineCards()
{
    if (!m_cardsLayout) {
        return;
    }
    qDeleteAll(m_routineCards);
    m_routineCards.clear();
    while (m_cardsLayout->count() > 0) delete m_cardsLayout->takeAt(0);
    m_presentations.clear();
    m_routineIds.clear();

    const int filterId = m_filterGroup ? m_filterGroup->checkedId() : 0;
    const QString search = m_searchEdit ? m_searchEdit->text().trimmed() : QString();
    const QVector<core::Routine> &routines = m_session->routines();
    for (const core::Routine &routine : routines) {
        const core::RoutineSummary summary =
            core::RoutineBuilder::summarizeRoutine(routine, m_session->exercises());
        if (!routine.name.contains(search, Qt::CaseInsensitive)
            || !routineMatchesFilter(routine, summary, filterId)) {
            continue;
        }
        const core::RoutinePresentation presentation =
            core::RoutineCatalog::presentationFor(routine);

        QString subtitle = QStringLiteral("%1 · %2 ej. · %3 series")
            .arg(summary.categoryLabel)
            .arg(summary.exerciseCount)
            .arg(summary.plannedSets);
        if (!summary.descriptionPreview.isEmpty()) {
            subtitle += QStringLiteral("\n") + summary.descriptionPreview;
        }

        auto *card = new RoutineCard(routine.name, subtitle,
                                     presentation.iconKey, m_cardsLayout->parentWidget(),
                                     presentation.accent, presentation.imagePath);
        if (!routine.description.trimmed().isEmpty()) {
            card->setToolTip(routine.description.trimmed());
        } else {
            card->setToolTip(subtitle);
        }
        const int visibleIndex = m_routineIds.size();
        m_routineCards.append(card);
        m_presentations.append(presentation);
        m_routineIds.append(routine.id);
        m_cardsLayout->addWidget(card);
        connect(card, &RoutineCard::clicked, this, [this, visibleIndex]() {
            selectRoutine(visibleIndex);
        });
    }
    m_cardsLayout->addStretch(1);

    if (!m_session->findRoutine(m_selectedRoutineId)) {
        m_selectedRoutineId = routines.isEmpty() ? QString() : routines.first().id;
        m_selectedExerciseId.clear();
    }
    m_currentIndex = m_routineIds.indexOf(m_selectedRoutineId);
    for (int i = 0; i < m_routineCards.size(); ++i) {
        m_routineCards.at(i)->setSelected(m_routineIds.at(i) == m_selectedRoutineId);
    }
    refreshDetail();
}

bool RutinasWidget::routineMatchesFilter(const core::Routine &routine,
                                         const core::RoutineSummary &summary,
                                         int filterId) const
{
    if (filterId <= 0) {
        return true;
    }
    const bool mixed = core::RoutineBuilder::isMixedRoutine(routine, m_session->exercises());
    if (filterId == 4) {
        return mixed || summary.categoryLabel == QStringLiteral("Mixta");
    }
    const core::TrainingCategory category = filterId == 1 ? core::TrainingCategory::Push
        : filterId == 2 ? core::TrainingCategory::Pull
                        : core::TrainingCategory::Legs;
    return !mixed && summary.categoryLabel == core::categoryLabel(category);
}

void RutinasWidget::reloadRoutines()
{
    rebuildRoutineCards();
}

void RutinasWidget::selectRoutine(int index)
{
    if (index < 0 || index >= m_routineIds.size()) {
        return;
    }
    m_selectedRoutineId = m_routineIds.at(index);
    m_currentIndex = index;
    m_selectedExerciseId.clear();
    for (int i = 0; i < m_routineCards.size(); ++i) {
        m_routineCards.at(i)->setSelected(i == index);
    }
    refreshDetail();
}

QString RutinasWidget::currentRoutineId() const
{
    return m_selectedRoutineId;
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

void RutinasWidget::refreshDetail()
{
    if (!m_detailTitle || !m_detailDescription || !m_detailTable) {
        return;
    }
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        m_selectedExerciseId.clear();
        m_detailTitle->setText(QStringLiteral("Sin rutina seleccionada"));
        m_detailDescription->clear();
        m_detailTable->setRowCount(0);
        updateSelectedIndicator();
        return;
    }

    const QString wantedExerciseId = m_selectedExerciseId;
    const QSignalBlocker blocker(m_detailTable);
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
            removeExerciseFromRoutine(exerciseId);
        });
        m_detailTable->setCellWidget(row, 5, actions.widget);
    }

    QString idToSelect = wantedExerciseId;
    if (!idToSelect.isEmpty()) {
        bool found = false;
        for (const core::RoutineExercise &item : routine->exercises) {
            if (item.exerciseId == idToSelect) {
                found = true;
                break;
            }
        }
        if (!found) {
            idToSelect.clear();
        }
    }
    if (idToSelect.isEmpty() && !routine->exercises.isEmpty()) {
        idToSelect = routine->exercises.first().exerciseId;
    }
    selectExerciseInTable(idToSelect);
}

void RutinasWidget::selectExerciseInTable(const QString &exerciseId)
{
    if (!m_detailTable || exerciseId.isEmpty()) {
        m_selectedExerciseId.clear();
        updateSelectedIndicator();
        return;
    }
    for (int row = 0; row < m_detailTable->rowCount(); ++row) {
        QTableWidgetItem *item = m_detailTable->item(row, 0);
        if (item && item->data(Qt::UserRole).toString() == exerciseId) {
            m_selectedExerciseId = exerciseId;
            m_detailTable->setCurrentCell(row, 0);
            m_detailTable->scrollToItem(item);
            updateSelectedIndicator();
            return;
        }
    }
    m_selectedExerciseId.clear();
    updateSelectedIndicator();
}

void RutinasWidget::rememberSelectedExercise(int row)
{
    if (!m_detailTable || row < 0) {
        m_selectedExerciseId.clear();
    } else if (QTableWidgetItem *item = m_detailTable->item(row, 0)) {
        m_selectedExerciseId = item->data(Qt::UserRole).toString();
    } else {
        m_selectedExerciseId.clear();
    }
    updateSelectedIndicator();
}

void RutinasWidget::updateSelectedIndicator()
{
    if (!m_selectedIndicator) {
        return;
    }
    if (m_selectedExerciseId.isEmpty()) {
        m_selectedIndicator->setText(QStringLiteral("Ningún ejercicio seleccionado"));
        return;
    }
    const core::Exercise *exercise = m_session ? m_session->findExercise(m_selectedExerciseId) : nullptr;
    m_selectedIndicator->setText(exercise
        ? QStringLiteral("Seleccionado: %1").arg(exercise->name)
        : QStringLiteral("Seleccionado: ejercicio del historial"));
}

void RutinasWidget::addExerciseFromConfig(const core::RoutineExercise &config)
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    auto updated = *routine;
    if (!core::RoutineBuilder::addExercise(updated, config.exerciseId,
        config.sets, config.reps, config.weightKg, m_session->exercises())) {
        return;
    }
    const QString previousExerciseId = m_selectedExerciseId;
    m_selectedRoutineId = routine->id;
    m_selectedExerciseId = config.exerciseId;
    if (!persistRoutine(updated)) {
        m_selectedExerciseId = previousExerciseId;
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
    m_selectedRoutineId = routine->id;
    m_selectedExerciseId = exerciseId;
    persistRoutine(updated);
}

void RutinasWidget::moveSelectedExercise(int delta)
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    if (m_detailTable && m_detailTable->currentRow() >= 0) {
        rememberSelectedExercise(m_detailTable->currentRow());
    }
    if (m_selectedExerciseId.isEmpty()) {
        return;
    }
    auto updated = *routine;
    if (!core::RoutineBuilder::moveExercise(updated, m_selectedExerciseId, delta)) {
        return;
    }
    m_selectedRoutineId = routine->id;
    persistRoutine(updated);
}

void RutinasWidget::moveSelectedExerciseUp()
{
    moveSelectedExercise(-1);
}

void RutinasWidget::moveSelectedExerciseDown()
{
    moveSelectedExercise(1);
}

void RutinasWidget::removeExerciseFromRoutine(const QString &exerciseId)
{
    const core::Routine *routine = currentRoutine();
    if (!routine || exerciseId.isEmpty()) {
        return;
    }
    auto updated = *routine;
    if (!core::RoutineBuilder::removeExercise(updated, exerciseId)) {
        return;
    }
    if (m_selectedExerciseId == exerciseId) {
        if (updated.exercises.isEmpty()) {
            m_selectedExerciseId.clear();
        } else {
            int removedIndex = 0;
            for (int i = 0; i < routine->exercises.size(); ++i) {
                if (routine->exercises.at(i).exerciseId == exerciseId) {
                    removedIndex = i;
                    break;
                }
            }
            const int nextIndex = qMin(removedIndex, updated.exercises.size() - 1);
            m_selectedExerciseId = updated.exercises.at(qMax(0, nextIndex)).exerciseId;
        }
    }
    m_selectedRoutineId = routine->id;
    persistRoutine(updated);
}

void RutinasWidget::openNewRoutineDialog()
{
    RoutineDialog dialog(false, this, m_session->exercises());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    core::Routine routine = dialog.routine();
    const QString previousId = m_selectedRoutineId;
    m_selectedRoutineId = routine.id;
    m_selectedExerciseId.clear();
    if (!persistRoutine(routine)) {
        m_selectedRoutineId = previousId;
        rebuildRoutineCards();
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
    m_selectedRoutineId = updated.id;
    persistRoutine(updated);
}

void RutinasWidget::duplicateCurrentRoutine()
{
    const core::Routine *routine = currentRoutine();
    if (!routine) {
        return;
    }
    const core::Routine copy =
        core::RoutineBuilder::duplicateRoutine(*routine, m_session->routineNames());
    const QString previousId = m_selectedRoutineId;
    const QString previousExerciseId = m_selectedExerciseId;

    // upsertRoutine emite routinesChanged de forma síncrona: fijar el id antes
    // permite que la reconstrucción seleccione ya la copia.
    m_selectedRoutineId = copy.id;
    if (!persistRoutine(copy)) {
        m_selectedRoutineId = previousId;
        m_selectedExerciseId = previousExerciseId;
        rebuildRoutineCards();
        return;
    }
    m_selectedExerciseId = previousExerciseId;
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
    if (!routine) {
        return;
    }
    if (m_detailTable && m_detailTable->currentRow() >= 0) {
        rememberSelectedExercise(m_detailTable->currentRow());
    }
    if (m_selectedExerciseId.isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Quitar ejercicio"),
                                 QStringLiteral("Selecciona un ejercicio de la tabla para quitarlo."));
        return;
    }
    removeExerciseFromRoutine(m_selectedExerciseId);
}

void RutinasWidget::applyExternalSearch(const QString &query)
{
    if (m_filterGroup) {
        if (QAbstractButton *allButton = m_filterGroup->button(0)) {
            allButton->setChecked(true);
        }
    }
    if (m_searchEdit) {
        m_searchEdit->setText(query.trimmed());
    }
    rebuildRoutineCards();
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

    const QVector<core::Routine> &routines = m_session->routines();
    const int index = m_session->indexOfRoutine(id);
    QString nextId;
    if (index >= 0) {
        if (index + 1 < routines.size()) {
            nextId = routines.at(index + 1).id;
        } else if (index > 0) {
            nextId = routines.at(index - 1).id;
        }
    }
    const QString previousId = m_selectedRoutineId;
    m_selectedRoutineId = nextId;
    m_selectedExerciseId.clear();
    if (!m_session->removeRoutine(id)) {
        m_selectedRoutineId = previousId;
        rebuildRoutineCards();
        QMessageBox::warning(this, QStringLiteral("No se pudo archivar"), m_session->lastError());
    }
}

} // namespace gymtrack
