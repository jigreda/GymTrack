#include "EjerciciosWidget.h"

#include "ExerciseDialog.h"
#include "SectionHeader.h"
#include "StyledButton.h"
#include "Theme.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

EjerciciosWidget::EjerciciosWidget(QWidget *parent)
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

QWidget *EjerciciosWidget::buildContent()
{
    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("mainBackground"));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    auto *header = new SectionHeader(QStringLiteral("Catálogo de ejercicios"),
                                     QStringLiteral("Administra tus ejercicios y grupos musculares"),
                                     QStringLiteral("+ Nuevo ejercicio"),
                                     QStringLiteral("plus"),
                                     content);
    connect(header->actionButton(), &QPushButton::clicked, this, &EjerciciosWidget::openNewExerciseDialog);
    layout->addWidget(header);

    // --- Búsqueda y filtros ---
    auto *filterPanel = new QFrame(content);
    filterPanel->setObjectName(QStringLiteral("panel"));
    auto *filterLayout = new QHBoxLayout(filterPanel);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    auto *searchBox = new QFrame(filterPanel);
    searchBox->setObjectName(QStringLiteral("searchBox"));
    auto *searchInner = new QHBoxLayout(searchBox);
    searchInner->setContentsMargins(4, 0, 6, 0);
    searchInner->setSpacing(8);
    auto *searchIcon = new QLabel(searchBox);
    searchIcon->setPixmap(theme::icon(QStringLiteral("search"),
                                      QColor(QStringLiteral("#9CA3AF")), 16)
                              .pixmap(QSize(16, 16)));
    m_searchEdit = new QLineEdit(searchBox);
    m_searchEdit->setObjectName(QStringLiteral("formInput"));
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar ejercicio..."));
    searchInner->addWidget(searchIcon);
    searchInner->addWidget(m_searchEdit);

    m_groupCombo = new QComboBox(filterPanel);
    m_groupCombo->setObjectName(QStringLiteral("formCombo"));
    m_groupCombo->addItems({QStringLiteral("Todos"), QStringLiteral("Pecho"),
                            QStringLiteral("Espalda"), QStringLiteral("Piernas"),
                            QStringLiteral("Hombros"), QStringLiteral("Bíceps"),
                            QStringLiteral("Tríceps"), QStringLiteral("Abdomen")});
    m_groupCombo->setFixedWidth(170);

    auto *clearButton = new StyledButton(QStringLiteral("Limpiar filtros"),
                                         QStringLiteral("filter"),
                                         QStringLiteral("ghostButton"),
                                         filterPanel,
                                         16);
    clearButton->setMinimumHeight(38);
    connect(clearButton, &QPushButton::clicked, this, &EjerciciosWidget::clearFilters);

    filterLayout->addWidget(searchBox, 2);
    filterLayout->addWidget(m_groupCombo);
    filterLayout->addWidget(clearButton);
    layout->addWidget(filterPanel);

    // --- Tabla de ejercicios ---
    auto *tablePanel = new QFrame(content);
    tablePanel->setObjectName(QStringLiteral("panel"));
    auto *tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(18, 16, 18, 16);
    tableLayout->setSpacing(12);

    auto *tableHeader = new QHBoxLayout();
    auto *tableTitle = new QLabel(QStringLiteral("Ejercicios (6)"), tablePanel);
    tableTitle->setObjectName(QStringLiteral("panelTitle"));
    auto *hint = new QLabel(QStringLiteral("Registros ficticios · el filtrado se implementará después"), tablePanel);
    hint->setObjectName(QStringLiteral("mutedLabel"));
    tableHeader->addWidget(tableTitle);
    tableHeader->addWidget(hint);
    tableHeader->addStretch(1);
    tableHeader->addWidget(theme::demoBadge(tablePanel));

    auto *table = new QTableWidget(tablePanel);
    fillTable(table);

    tableLayout->addLayout(tableHeader);
    tableLayout->addWidget(table);
    layout->addWidget(tablePanel);
    layout->addStretch(1);

    return content;
}

void EjerciciosWidget::fillTable(QTableWidget *table)
{
    theme::configureTable(table,
                          {QStringLiteral("ID"), QStringLiteral("Nombre"),
                           QStringLiteral("Grupo muscular"), QStringLiteral("Descripción"),
                           QStringLiteral("Acciones")},
                          46);

    struct Row {
        const char *id;
        const char *name;
        const char *group;
        const char *description;
    };
    const Row rows[] = {
        {"1", "Press de banca", "Pecho", "Movimiento básico de empuje para pecho y tríceps."},
        {"2", "Dominadas", "Espalda", "Tracción vertical con peso corporal."},
        {"3", "Sentadilla", "Piernas", "Ejercicio compuesto de piernas y core."},
        {"4", "Press militar", "Hombros", "Empuje vertical sentado o de pie."},
        {"5", "Curl de bíceps", "Bíceps", "Flexión de codo con mancuernas o barra."},
        {"6", "Extensión de tríceps", "Tríceps", "Extensión de codo en polea o con mancuerna."},
    };

    table->setRowCount(static_cast<int>(sizeof(rows) / sizeof(rows[0])));
    for (int row = 0; row < table->rowCount(); ++row) {
        const QString values[] = {
            QString::fromUtf8(rows[row].id),
            QString::fromUtf8(rows[row].name),
            QString::fromUtf8(rows[row].group),
            QString::fromUtf8(rows[row].description),
        };
        for (int column = 0; column < 4; ++column) {
            table->setItem(row, column, new QTableWidgetItem(values[column]));
        }
        const auto actions = theme::makeTableActions(table);
        connect(actions.edit, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Editar ejercicio: implementación pendiente."));
        });
        connect(actions.remove, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Eliminar ejercicio: implementación pendiente."));
        });
        table->setCellWidget(row, 4, actions.widget);
    }
    table->setMinimumHeight(320);
}

void EjerciciosWidget::openNewExerciseDialog()
{
    ExerciseDialog dialog(this);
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
    theme::showDemoNotice(this, QStringLiteral("Filtros reiniciados visualmente (sin búsqueda real)."));
}

} // namespace gymtrack
