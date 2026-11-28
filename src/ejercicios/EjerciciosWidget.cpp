#include "EjerciciosWidget.h"

#include "ExerciseDialog.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/TrainingTypes.h"
#include "core/GymSession.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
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
    auto *categoryLabel = new QLabel(QStringLiteral("Categoría"), filterPanel);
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
    connect(m_categoryGroup, &QButtonGroup::idClicked, this,
            [this](int) { applyFilters(); });

    auto *controlsRow = new QHBoxLayout();
    controlsRow->setSpacing(12);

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

    controlsRow->addWidget(searchBox, 2);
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
    m_filterHint = new QLabel(QStringLiteral("Filtros activos · catálogo de demostración"), tablePanel);
    m_filterHint->setObjectName(QStringLiteral("mutedLabel"));
    tableHeader->addWidget(m_tableTitle);
    tableHeader->addWidget(m_filterHint);
    tableHeader->addStretch(1);

    m_table = new QTableWidget(tablePanel);
    theme::configureTable(m_table,
                          {QStringLiteral("ID"), QStringLiteral("Nombre"),
                           QStringLiteral("Grupo muscular"), QStringLiteral("Categoría"),
                           QStringLiteral("Descripción"), QStringLiteral("Acciones")},
                          44);

    tableLayout->addLayout(tableHeader);
    tableLayout->addWidget(m_table);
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

    const core::TrainingCategory category =
            core::categoryFromFilterIndex(m_categoryGroup->checkedId());
    const core::MuscleGroup group =
            core::muscleGroupFromLabel(m_groupCombo->currentText());
    const QVector<core::Exercise> exercises =
            m_session->filterExercises(category, m_searchEdit->text(), group);

    fillTable(exercises);

    if (m_tableTitle) {
        m_tableTitle->setText(QStringLiteral("Ejercicios (%1)").arg(exercises.size()));
    }
    if (m_filterHint) {
        QString hint = QStringLiteral("Filtro: %1 · grupo: %2")
                .arg(core::categoryLabel(category), m_groupCombo->currentText());
        if (!m_searchEdit->text().trimmed().isEmpty()) {
            hint += QStringLiteral(" · búsqueda: \"%1\"").arg(m_searchEdit->text().trimmed());
        }
        m_filterHint->setText(hint);
    }
}

void EjerciciosWidget::fillTable(const QVector<core::Exercise> &exercises)
{
    m_table->setRowCount(exercises.size());
    for (int row = 0; row < exercises.size(); ++row) {
        const core::Exercise &exercise = exercises.at(row);

        auto *idItem = new QTableWidgetItem(exercise.id);
        auto *nameItem = new QTableWidgetItem(exercise.name);
        auto *groupItem = new QTableWidgetItem(core::muscleGroupLabel(exercise.muscleGroup));
        auto *categoryItem = new QTableWidgetItem(
            core::categoryLabel(exercise.category).toUpper());
        auto *descriptionItem = new QTableWidgetItem(exercise.description);

        QFont categoryFont = categoryItem->font();
        categoryFont.setBold(true);
        categoryItem->setFont(categoryFont);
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

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, nameItem);
        m_table->setItem(row, 2, groupItem);
        m_table->setItem(row, 3, categoryItem);
        m_table->setItem(row, 4, descriptionItem);

        const auto actions = theme::makeTableActions(m_table);
        connect(actions.edit, &QPushButton::clicked, this, [this, exercise]() {
            ExerciseDialog dialog(m_session, this, &exercise);
            dialog.exec();
        });
        connect(actions.remove, &QPushButton::clicked, this, [this, exercise]() {
            if (QMessageBox::question(this, QStringLiteral("Archivar ejercicio"),
                QStringLiteral("¿Archivar %1? Se conservará en las rutinas y el historial existentes.")
                    .arg(exercise.name), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
            if (!m_session->archiveExercise(exercise.id)) {
                QMessageBox::warning(this, QStringLiteral("No se pudo archivar"), m_session->lastError());
            }
        });
        m_table->setCellWidget(row, 5, actions.widget);
    }
    m_table->setMinimumHeight(280);
}

void EjerciciosWidget::openNewExerciseDialog()
{
    ExerciseDialog dialog(m_session, this);
    dialog.exec();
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
    applyFilters();
    if (m_filterHint) {
        m_filterHint->setText(QStringLiteral("Filtros reiniciados · catálogo completo"));
    }
}

} // namespace gymtrack
