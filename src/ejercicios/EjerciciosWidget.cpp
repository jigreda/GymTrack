#include "EjerciciosWidget.h"

#include "ExerciseDialog.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/TrainingTypes.h"
#include "core/GymSession.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QMessageBox>

namespace gymtrack {

EjerciciosWidget::EjerciciosWidget(QWidget *parent)
    : EjerciciosWidget(nullptr, parent)
{
}

EjerciciosWidget::EjerciciosWidget(core::GymSession *session, QWidget *parent)
    : QWidget(parent)
    , m_session(session)
{
    if (!m_session) m_session = new core::GymSession(this);
    connect(m_session, &core::GymSession::exercisesChanged, this, &EjerciciosWidget::applyFilters);
    connect(m_session, &core::GymSession::routinesChanged, this, &EjerciciosWidget::applyFilters);
    connect(m_session, &core::GymSession::workoutsChanged, this, &EjerciciosWidget::applyFilters);
    setObjectName(QStringLiteral("mainBackground"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(buildContent());
    root->addWidget(scroll);
}

QWidget *EjerciciosWidget::buildContent()
{
    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("mainBackground"));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    auto *header = new SectionHeader(QStringLiteral("Catálogo de ejercicios"),
                                     QStringLiteral("Filtra por Push, Pull o Legs y elige tus ejercicios"),
                                     QStringLiteral("+ Nuevo ejercicio"),
                                     QStringLiteral("plus"),
                                     content);
    connect(header->actionButton(), &QPushButton::clicked, this, &EjerciciosWidget::openNewExerciseDialog);
    layout->addWidget(header);

    // --- Filtros: categoría + búsqueda + grupo muscular ---
    auto *filterPanel = new QFrame(content);
    filterPanel->setObjectName(QStringLiteral("panel"));
    auto *filterLayout = new QVBoxLayout(filterPanel);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    auto *categoryRow = new QHBoxLayout();
    categoryRow->setSpacing(8);
    auto *categoryLabel = new QLabel(QStringLiteral("Filtrar por categoría"), filterPanel);
    categoryLabel->setObjectName(QStringLiteral("formLabel"));
    categoryRow->addWidget(categoryLabel);

    m_categoryGroup = new QButtonGroup(filterPanel);
    m_categoryGroup->setExclusive(true);
    const QStringList filterLabels = core::pplFilterLabels();
    for (int i = 0; i < filterLabels.size(); ++i) {
        auto *chip = new QPushButton(filterLabels.at(i), filterPanel);
        chip->setObjectName(QStringLiteral("filterChip"));
        chip->setCheckable(true);
        chip->setChecked(i == 0);
        chip->setMinimumHeight(32);
        chip->setCursor(Qt::PointingHandCursor);
        m_categoryGroup->addButton(chip, i);
        categoryRow->addWidget(chip);
    }
    categoryRow->addStretch(1);
    m_showArchivedCheck = new QCheckBox(QStringLiteral("Mostrar archivados"), filterPanel);
    m_showArchivedCheck->setObjectName(QStringLiteral("showArchivedExercises"));
    m_showArchivedCheck->setCursor(Qt::PointingHandCursor);
    categoryRow->addWidget(m_showArchivedCheck);
    connect(m_categoryGroup, &QButtonGroup::idClicked, this,
            [this](int) { applyFilters(); });
    connect(m_showArchivedCheck, &QCheckBox::toggled, this,
            [this](bool) { applyFilters(); });

    auto *controlsRow = new QHBoxLayout();
    controlsRow->setSpacing(12);
    auto *searchLabel = new QLabel(QStringLiteral("Buscar"), filterPanel);
    searchLabel->setObjectName(QStringLiteral("formLabel"));
    controlsRow->addWidget(searchLabel);

    auto *searchBox = new QFrame(filterPanel);
    searchBox->setObjectName(QStringLiteral("searchBox"));
    auto *searchInner = new QHBoxLayout(searchBox);
    searchInner->setContentsMargins(4, 0, 6, 0);
    searchInner->setSpacing(8);
    auto *searchIcon = new QLabel(searchBox);
    searchIcon->setPixmap(theme::icon(QStringLiteral("search"),
                                      theme::color::muted(), 16)
                              .pixmap(QSize(16, 16)));
    m_searchEdit = new QLineEdit(searchBox);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar ejercicio por nombre..."));
    searchInner->addWidget(searchIcon);
    searchInner->addWidget(m_searchEdit);

    m_groupCombo = new QComboBox(filterPanel);
    m_groupCombo->setObjectName(QStringLiteral("formCombo"));
    m_groupCombo->addItems(core::muscleGroupLabels());
    m_groupCombo->setFixedWidth(170);

    auto *clearButton = new StyledButton(QStringLiteral("Limpiar filtros"),
                                         QStringLiteral("filter"),
                                         QStringLiteral("ghostButton"),
                                         filterPanel,
                                         16);
    clearButton->setMinimumHeight(34);

    auto *groupLabel = new QLabel(QStringLiteral("Grupo"), filterPanel);
    groupLabel->setObjectName(QStringLiteral("formLabel"));
    controlsRow->addWidget(searchBox, 2);
    controlsRow->addWidget(groupLabel);
    controlsRow->addWidget(m_groupCombo);
    controlsRow->addWidget(clearButton);

    filterLayout->addLayout(categoryRow);
    filterLayout->addLayout(controlsRow);
    layout->addWidget(filterPanel);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &EjerciciosWidget::applyFilters);
    connect(m_groupCombo, &QComboBox::currentTextChanged, this, &EjerciciosWidget::applyFilters);
    connect(clearButton, &QPushButton::clicked, this, &EjerciciosWidget::clearFilters);

    // --- Tabla de ejercicios ---
    auto *tablePanel = new QFrame(content);
    tablePanel->setObjectName(QStringLiteral("panel"));
    auto *tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(18, 16, 18, 16);
    tableLayout->setSpacing(12);

    auto *tableHeader = new QHBoxLayout();
    m_tableTitle = new QLabel(QStringLiteral("Ejercicios"), tablePanel);
    m_tableTitle->setObjectName(QStringLiteral("panelTitle"));
    m_filterHint = new QLabel(QStringLiteral("Filtros activos · catálogo local"), tablePanel);
    m_filterHint->setObjectName(QStringLiteral("filterStatus"));
    tableHeader->addWidget(m_tableTitle);
    tableHeader->addWidget(m_filterHint);
    tableHeader->addStretch(1);

    m_table = new QTableWidget(tablePanel);
    m_table->setObjectName(QStringLiteral("exercisesTable"));
    theme::configureTable(m_table,
                          {QStringLiteral("Código"), QStringLiteral("Nombre"),
                           QStringLiteral("Grupo muscular"), QStringLiteral("Categoría"),
                           QStringLiteral("Descripción"), QStringLiteral("Acciones")},
                          44);
    auto *tableHeaderView = m_table->horizontalHeader();
    tableHeaderView->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 90);
    tableHeaderView->setSectionResizeMode(1, QHeaderView::Stretch);
    tableHeaderView->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->setColumnWidth(2, 146);
    tableHeaderView->setSectionResizeMode(3, QHeaderView::Fixed);
    m_table->setColumnWidth(3, 104);
    tableHeaderView->setSectionResizeMode(4, QHeaderView::Stretch);
    tableHeaderView->setSectionResizeMode(5, QHeaderView::Fixed);
    m_table->setColumnWidth(5, 112);

    m_emptyState = new QLabel(QStringLiteral("No se encontraron ejercicios con los filtros actuales."),
                              tablePanel);
    m_emptyState->setObjectName(QStringLiteral("emptyStateLabel"));
    m_emptyState->setAlignment(Qt::AlignCenter);
    m_emptyState->setWordWrap(true);
    m_emptyState->setVisible(false);

    tableLayout->addLayout(tableHeader);
    tableLayout->addWidget(m_table);
    tableLayout->addWidget(m_emptyState);
    layout->addWidget(tablePanel);
    layout->addStretch(1);

    applyFilters();
    return content;
}

void EjerciciosWidget::applyFilters()
{
    if (!m_table || !m_searchEdit || !m_groupCombo || !m_categoryGroup) {
        return;
    }

    const int archivedCount = m_session->archivedExerciseCount();
    if (m_showArchivedCheck) {
        m_showArchivedCheck->setText(archivedCount > 0
            ? QStringLiteral("Mostrar archivados (%1)").arg(archivedCount)
            : QStringLiteral("Mostrar archivados"));
    }

    const bool includeArchived = m_showArchivedCheck && m_showArchivedCheck->isChecked();
    const core::TrainingCategory category =
            core::categoryFromFilterIndex(m_categoryGroup->checkedId());
    const core::MuscleGroup group =
            core::muscleGroupFromLabel(m_groupCombo->currentText());
    const QVector<core::Exercise> exercises =
            m_session->filterExercises(category, m_searchEdit->text(), group, includeArchived);

    fillTable(exercises);

    if (m_tableTitle) {
        m_tableTitle->setText(QStringLiteral("Ejercicios (%1)").arg(exercises.size()));
    }
    if (m_filterHint) {
        QString hint = QStringLiteral("Categoría activa: %1 · grupo: %2")
                .arg(core::categoryLabel(category), m_groupCombo->currentText());
        if (includeArchived) {
            hint += QStringLiteral(" · incluye archivados");
        }
        if (!m_searchEdit->text().trimmed().isEmpty()) {
            hint += QStringLiteral(" · búsqueda: \"%1\"").arg(m_searchEdit->text().trimmed());
        }
        m_filterHint->setText(hint);
    }
    if (m_emptyState) {
        const bool empty = exercises.isEmpty();
        m_emptyState->setVisible(empty);
        m_table->setVisible(!empty);
    }
}

void EjerciciosWidget::fillTable(const QVector<core::Exercise> &exercises)
{
    m_table->setRowCount(exercises.size());
    for (int row = 0; row < exercises.size(); ++row) {
        const core::Exercise &exercise = exercises.at(row);
        const core::ExerciseUsage usage = m_session->exerciseUsage(exercise.id);

        auto *idItem = new QTableWidgetItem(core::ExerciseCatalog::displayCode(exercise.id));
        idItem->setData(Qt::UserRole, exercise.id);
        idItem->setToolTip(QStringLiteral("ID interno: %1\nUsado en %2 rutinas y %3 entrenamientos")
                               .arg(exercise.id)
                               .arg(usage.routineCount)
                               .arg(usage.workoutCount));

        const QString displayName = exercise.archived
                ? QStringLiteral("%1 (Archivado)").arg(exercise.name)
                : exercise.name;
        auto *nameItem = new QTableWidgetItem(displayName);
        auto *groupItem = new QTableWidgetItem(core::muscleGroupLabel(exercise.muscleGroup));
        auto *categoryItem = new QTableWidgetItem(
            core::categoryLabel(exercise.category).toUpper());
        auto *descriptionItem = new QTableWidgetItem(exercise.description);

        QFont categoryFont = categoryItem->font();
        categoryFont.setBold(true);
        categoryItem->setFont(categoryFont);
        if (exercise.archived) {
            for (auto *item : {idItem, nameItem, groupItem, categoryItem, descriptionItem}) {
                item->setForeground(theme::color::muted());
            }
        } else {
            switch (exercise.category) {
            case core::TrainingCategory::Push:
                categoryItem->setForeground(theme::color::red());
                break;
            case core::TrainingCategory::Pull:
                categoryItem->setForeground(theme::color::brightRed());
                break;
            case core::TrainingCategory::Legs:
                categoryItem->setForeground(theme::color::orange());
                break;
            default:
                categoryItem->setForeground(theme::color::muted());
                break;
            }
        }

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, nameItem);
        m_table->setItem(row, 2, groupItem);
        m_table->setItem(row, 3, categoryItem);
        m_table->setItem(row, 4, descriptionItem);

        if (exercise.archived) {
            auto *container = new QWidget(m_table);
            auto *actionsLayout = new QHBoxLayout(container);
            actionsLayout->setContentsMargins(0, 0, 0, 0);
            actionsLayout->setSpacing(6);
            auto *restoreButton = new QPushButton(QStringLiteral("Restaurar"), container);
            restoreButton->setObjectName(QStringLiteral("tableActionButton"));
            restoreButton->setProperty("exerciseId", exercise.id);
            restoreButton->setToolTip(QStringLiteral("Restaurar ejercicio al catálogo activo"));
            restoreButton->setCursor(Qt::PointingHandCursor);
            connect(restoreButton, &QPushButton::clicked, this, [this, exercise]() {
                if (!m_session->restoreExercise(exercise.id)) {
                    QMessageBox::warning(this, QStringLiteral("No se pudo restaurar"), m_session->lastError());
                }
            });
            actionsLayout->addWidget(restoreButton);
            actionsLayout->addStretch(1);
            m_table->setCellWidget(row, 5, container);
        } else {
            const auto actions = theme::makeTableActions(m_table);
            connect(actions.edit, &QPushButton::clicked, this, [this, exercise]() {
                ExerciseDialog dialog(m_session, this, &exercise);
                dialog.exec();
            });
            connect(actions.remove, &QPushButton::clicked, this, [this, exercise, usage]() {
                QString detail = QStringLiteral("¿Archivar %1? Se conservará en las rutinas y el historial existentes.")
                                     .arg(exercise.name);
                if (usage.routineCount > 0 || usage.workoutCount > 0) {
                    detail += QStringLiteral("\n\nUso actual: %1 rutina(s) activa(s) y %2 entrenamiento(s).")
                                  .arg(usage.routineCount)
                                  .arg(usage.workoutCount);
                }
                if (QMessageBox::question(this, QStringLiteral("Archivar ejercicio"),
                    detail, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
                if (!m_session->archiveExercise(exercise.id)) {
                    QMessageBox::warning(this, QStringLiteral("No se pudo archivar"), m_session->lastError());
                }
            });
            m_table->setCellWidget(row, 5, actions.widget);
        }
    }
    m_table->setMinimumHeight(280);
}

void EjerciciosWidget::openNewExerciseDialog()
{
    ExerciseDialog dialog(m_session, this);
    dialog.exec();
}

void EjerciciosWidget::applyExternalSearch(const QString &query)
{
    if (m_groupCombo) {
        m_groupCombo->setCurrentIndex(0);
    }
    if (m_categoryGroup) {
        if (QAbstractButton *button = m_categoryGroup->button(0)) {
            button->setChecked(true);
        }
    }
    if (m_showArchivedCheck) {
        m_showArchivedCheck->setChecked(false);
    }
    if (m_searchEdit) {
        m_searchEdit->setText(query.trimmed());
    }
    applyFilters();
}

void EjerciciosWidget::clearFilters()
{
    if (m_searchEdit) {
        m_searchEdit->clear();
    }
    if (m_groupCombo) {
        m_groupCombo->setCurrentIndex(0);
    }
    if (m_categoryGroup) {
        if (QAbstractButton *button = m_categoryGroup->button(0)) {
            button->setChecked(true);
        }
    }
    if (m_showArchivedCheck) {
        m_showArchivedCheck->setChecked(false);
    }
    applyFilters();
    if (m_filterHint) {
        m_filterHint->setText(QStringLiteral("Filtros reiniciados · catálogo completo"));
    }
}

} // namespace gymtrack
