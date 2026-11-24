#include "ProgresoWidget.h"

#include "LineChartWidget.h"
#include "SectionHeader.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "WorkoutDialog.h"
#include "core/ExerciseCatalog.h"
#include "core/GymSession.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

ProgresoWidget::ProgresoWidget(core::GymSession *session, QWidget *parent)
    : QWidget(parent)
    , m_session(session)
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

QWidget *ProgresoWidget::buildContent()
{
    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("mainBackground"));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    auto *header = new SectionHeader(QStringLiteral("Mi progreso"),
                                     QStringLiteral("Registra tus entrenamientos y analiza tu rendimiento"),
                                     QStringLiteral("+ Registrar entrenamiento"),
                                     QStringLiteral("plus"),
                                     content);
    connect(header->actionButton(), &QPushButton::clicked, this, &ProgresoWidget::openWorkoutDialog);
    layout->addWidget(header);

    // --- Estadísticas ---
    auto *statsRow = new QHBoxLayout();
    statsRow->setSpacing(16);
    statsRow->addWidget(new StatCard(QStringLiteral("Entrenamientos realizados"),
                                     QStringLiteral("18"), QStringLiteral("activity"),
                                     content, QStringLiteral("red"),
                                     QStringLiteral(":/images/hero-gym.jpg"),
                                     QStringLiteral("photo")), 1);
    statsRow->addWidget(new StatCard(QStringLiteral("Peso máximo registrado"),
                                     QStringLiteral("100 kg"), QStringLiteral("target"),
                                     content, QStringLiteral("orange"),
                                     QStringLiteral(":/images/stat-weights.jpg"),
                                     QStringLiteral("photo")), 1);
    statsRow->addWidget(new StatCard(QStringLiteral("Último entrenamiento"),
                                     QStringLiteral("Push"), QStringLiteral("calendar"),
                                     content, QStringLiteral("red"),
                                     QString(), QStringLiteral("calendar")), 1);
    layout->addLayout(statsRow);

    // --- Filtros visuales ---
    auto *filterPanel = new QFrame(content);
    filterPanel->setObjectName(QStringLiteral("panel"));
    auto *filterLayout = new QHBoxLayout(filterPanel);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    auto *fromDate = new QDateEdit(filterPanel);
    fromDate->setObjectName(QStringLiteral("formDate"));
    fromDate->setCalendarPopup(true);
    fromDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    fromDate->setDate(QDate(2026, 1, 1));

    auto *toDate = new QDateEdit(filterPanel);
    toDate->setObjectName(QStringLiteral("formDate"));
    toDate->setCalendarPopup(true);
    toDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    toDate->setDate(QDate(2026, 12, 31));

    auto *exerciseFilter = new QComboBox(filterPanel);
    exerciseFilter->setObjectName(QStringLiteral("formCombo"));
    exerciseFilter->addItem(QStringLiteral("Todos los ejercicios"));
    exerciseFilter->addItems(core::ExerciseCatalog::names());

    auto *applyButton = new StyledButton(QStringLiteral("Aplicar filtros"),
                                         QStringLiteral("filter"), QStringLiteral("ghostButton"),
                                         filterPanel, 16);
    applyButton->setMinimumHeight(34);
    connect(applyButton, &QPushButton::clicked, this, &ProgresoWidget::applyFiltersDemo);

    auto *addLabel = new QLabel(QStringLiteral("Filtros visuales · sin consultas reales"), filterPanel);
    addLabel->setObjectName(QStringLiteral("mutedLabel"));

    filterLayout->addWidget(new QLabel(QStringLiteral("Desde"), filterPanel));
    filterLayout->addWidget(fromDate);
    filterLayout->addWidget(new QLabel(QStringLiteral("Hasta"), filterPanel));
    filterLayout->addWidget(toDate);
    filterLayout->addWidget(exerciseFilter, 1);
    filterLayout->addWidget(applyButton);
    filterLayout->addWidget(addLabel);
    layout->addWidget(filterPanel);

    // --- Historial ---
    auto *historyPanel = new QFrame(content);
    historyPanel->setObjectName(QStringLiteral("panel"));
    auto *historyLayout = new QVBoxLayout(historyPanel);
    historyLayout->setContentsMargins(18, 16, 18, 16);
    historyLayout->setSpacing(12);

    auto *historyHeader = new QHBoxLayout();
    auto *historyTitle = new QLabel(QStringLiteral("Historial de entrenamientos"), historyPanel);
    historyTitle->setObjectName(QStringLiteral("panelTitle"));
    historyHeader->addWidget(historyTitle);
    historyHeader->addStretch(1);
    historyHeader->addWidget(theme::demoBadge(historyPanel));

    auto *historyTable = new QTableWidget(historyPanel);
    theme::configureTable(historyTable,
                          {QStringLiteral("Fecha"), QStringLiteral("Rutina"),
                           QStringLiteral("Ejercicio"), QStringLiteral("Series realizadas"),
                           QStringLiteral("Repeticiones"), QStringLiteral("Peso"),
                           QStringLiteral("Acciones")},
                          38);
    historyTable->setRowCount(4);

    const QString rows[4][6] = {
        {"2026-11-14", "Push", "Press de banca", "3", "10", "60 kg"},
        {"2026-11-12", "Pull", "Dominadas", "4", "8", "—"},
        {"2026-11-10", "Legs", "Sentadilla", "4", "10", "80 kg"},
        {"2026-11-08", "Legs", "Peso muerto", "3", "6", "100 kg"},
    };
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 6; ++column) {
            historyTable->setItem(row, column, new QTableWidgetItem(rows[row][column]));
        }
        const auto actions = theme::makeTableActions(historyTable);
        connect(actions.edit, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Editar entrenamiento: pendiente."));
        });
        connect(actions.remove, &QPushButton::clicked, this, [this]() {
            theme::showDemoNotice(this, QStringLiteral("Eliminar entrenamiento: pendiente."));
        });
        historyTable->setCellWidget(row, 6, actions.widget);
    }
    historyTable->setMinimumHeight(216);

    historyLayout->addLayout(historyHeader);
    historyLayout->addWidget(historyTable);
    layout->addWidget(historyPanel);

    // --- Evolución ---
    auto *evolutionPanel = new QFrame(content);
    evolutionPanel->setObjectName(QStringLiteral("panel"));
    auto *evolutionLayout = new QVBoxLayout(evolutionPanel);
    evolutionLayout->setContentsMargins(18, 16, 18, 16);
    evolutionLayout->setSpacing(12);

    auto *evolutionHeader = new QHBoxLayout();
    auto *evolutionTitle = new QLabel(QStringLiteral("Evolución del entrenamiento"), evolutionPanel);
    evolutionTitle->setObjectName(QStringLiteral("panelTitle"));
    auto *evolutionHint = new QLabel(QStringLiteral("Peso máximo por ejercicio · datos ficticios"), evolutionPanel);
    evolutionHint->setObjectName(QStringLiteral("mutedLabel"));
    evolutionHeader->addWidget(evolutionTitle);
    evolutionHeader->addWidget(evolutionHint);
    evolutionHeader->addStretch(1);
    evolutionHeader->addWidget(theme::demoBadge(evolutionPanel));

    auto *evolutionRow = new QHBoxLayout();
    evolutionRow->setSpacing(16);

    auto *chart = new LineChartWidget(evolutionPanel);
    chart->setLabels({QStringLiteral("ENE"), QStringLiteral("FEB"), QStringLiteral("MAR"),
                      QStringLiteral("ABR"), QStringLiteral("MAY"), QStringLiteral("JUN"),
                      QStringLiteral("JUL"), QStringLiteral("AGO")});
    chart->setSeries({{QStringLiteral("Peso máximo"),
                       theme::color::red(),
                       {55.0, 61.0, 60.0, 70.0, 76.0, 84.0, 92.0, 100.0}}});
    chart->setMinimumWidth(360);

    auto *evolutionTable = new QTableWidget(evolutionPanel);
    theme::configureTable(evolutionTable,
                          {QStringLiteral("Fecha"), QStringLiteral("Ejercicio"),
                           QStringLiteral("Peso máximo")},
                          36);
    evolutionTable->setRowCount(4);
    const QString evolutionRows[4][3] = {
        {"2026-05-10", "Press de banca", "70 kg"},
        {"2026-06-15", "Press de banca", "80 kg"},
        {"2026-07-20", "Sentadilla", "90 kg"},
        {"2026-08-25", "Peso muerto", "100 kg"},
    };
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 3; ++column) {
            evolutionTable->setItem(row, column, new QTableWidgetItem(evolutionRows[row][column]));
        }
    }
    evolutionTable->setMinimumWidth(300);

    evolutionRow->addWidget(chart, 3);
    evolutionRow->addWidget(evolutionTable, 2);

    evolutionLayout->addLayout(evolutionHeader);
    evolutionLayout->addLayout(evolutionRow, 1);
    layout->addWidget(evolutionPanel);
    layout->addStretch(1);

    return content;
}

void ProgresoWidget::openWorkoutDialog()
{
    WorkoutDialog dialog(m_session, nullptr, this);
    dialog.exec();
}

void ProgresoWidget::applyFiltersDemo()
{
    theme::showDemoNotice(this,
                          QStringLiteral("Los filtros son visuales: no se realizó ninguna consulta."));
}

} // namespace gymtrack
