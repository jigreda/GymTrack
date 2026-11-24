#include "DashboardWidget.h"

#include "LineChartWidget.h"
#include "RoutineCard.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "DashboardBanner.h"
#include "PersonalRecordsPanel.h"
#include "core/GestorProgreso.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

DashboardWidget::DashboardWidget(core::GestorProgreso *manager, QWidget *parent)
    : QWidget(parent)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("mainBackground"));

    if (m_manager) {
        connect(m_manager, &core::GestorProgreso::progresoChanged,
                this, &DashboardWidget::reloadProgressStats);
    }

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    scroll->setWidget(buildContent());
    root->addWidget(scroll);
}

QWidget *DashboardWidget::buildContent()
{
    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("mainBackground"));

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    layout->addWidget(new DashboardBanner(content));

    // --- Tarjetas de estadísticas ---
    auto *statsRow = new QHBoxLayout();
    statsRow->setSpacing(16);
    statsRow->addWidget(new StatCard(QStringLiteral("Ejercicios registrados"),
                                     QStringLiteral("24"),
                                     QStringLiteral("dumbbell"),
                                     content,
                                     QStringLiteral("red"),
                                     QStringLiteral(":/images/stat-equipment.jpg"),
                                     QStringLiteral("photo")), 1);
    statsRow->addWidget(new StatCard(QStringLiteral("Rutinas creadas"),
                                     QStringLiteral("4"),
                                     QStringLiteral("calendar"),
                                     content,
                                     QStringLiteral("orange"),
                                     QString(),
                                     QStringLiteral("calendar")), 1);
    m_workoutsCard = new StatCard(QStringLiteral("Entrenamientos realizados"),
                                  QStringLiteral("0"),
                                  QStringLiteral("activity"),
                                  content,
                                  QStringLiteral("red"),
                                  QStringLiteral(":/images/stat-weights.jpg"),
                                  QStringLiteral("photo"));
    statsRow->addWidget(m_workoutsCard, 1);
    layout->addLayout(statsRow);
    reloadProgressStats();

    // --- Rutinas destacadas ---
    auto *routinesTitleRow = new QHBoxLayout();
    routinesTitleRow->setSpacing(12);
    auto *routinesTitle = new QLabel(QStringLiteral("Rutinas destacadas"), content);
    routinesTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto *routinesHint = new QLabel(QStringLiteral("Ejemplos visuales · sin datos reales"), content);
    routinesHint->setObjectName(QStringLiteral("sectionSubtitle"));
    auto *viewAll = new StyledButton(QStringLiteral("Ver todas"),
                                     QStringLiteral("chevron-right"),
                                     QStringLiteral("linkButton"),
                                     content,
                                     14);
    connect(viewAll, &QPushButton::clicked, content, []() {
        theme::showDemoNotice(nullptr,
                              QStringLiteral("La vista completa de rutinas está en el módulo Rutinas."));
    });
    routinesTitleRow->addWidget(routinesTitle);
    routinesTitleRow->addWidget(routinesHint);
    routinesTitleRow->addStretch(1);
    routinesTitleRow->addWidget(viewAll);
    layout->addLayout(routinesTitleRow);

    auto *routinesRow = new QHBoxLayout();
    routinesRow->setSpacing(16);
    auto *push = new RoutineCard(QStringLiteral("Push"),
                                 QStringLiteral("Pecho · Hombros · Tríceps"),
                                 QStringLiteral("dumbbell"),
                                 content,
                                 QStringLiteral("red"),
                                 QStringLiteral(":/images/routine-push.jpg"));
    push->setSelected(true);
    routinesRow->addWidget(push, 1);
    routinesRow->addWidget(new RoutineCard(QStringLiteral("Pull"),
                                           QStringLiteral("Espalda · Bíceps"),
                                           QStringLiteral("activity"),
                                           content,
                                           QStringLiteral("orange"),
                                           QStringLiteral(":/images/routine-pull.jpg")), 1);
    routinesRow->addWidget(new RoutineCard(QStringLiteral("Legs"),
                                           QStringLiteral("Piernas"),
                                           QStringLiteral("bolt"),
                                           content,
                                           QStringLiteral("red"),
                                           QStringLiteral(":/images/routine-legs.jpg")), 1);
    layout->addLayout(routinesRow);

    // --- Evolución y récords personales ---
    auto *chartPanel = new QFrame(content);
    chartPanel->setObjectName(QStringLiteral("panel"));
    auto *chartLayout = new QVBoxLayout(chartPanel);
    chartLayout->setContentsMargins(18, 16, 18, 16);
    chartLayout->setSpacing(10);

    auto *chartHeader = new QHBoxLayout();
    auto *chartTitle = new QLabel(QStringLiteral("Evolución de fuerza"), chartPanel);
    chartTitle->setObjectName(QStringLiteral("panelTitle"));
    auto *chartSubtitle = new QLabel(QStringLiteral("Valores ficticios · últimos 6 meses"), chartPanel);
    chartSubtitle->setObjectName(QStringLiteral("mutedLabel"));
    chartHeader->addWidget(chartTitle);
    chartHeader->addWidget(chartSubtitle);
    chartHeader->addStretch(1);
    chartHeader->addWidget(theme::demoBadge(chartPanel));

    auto *chart = new LineChartWidget(chartPanel);
    chart->setLabels({QStringLiteral("ENE"), QStringLiteral("FEB"), QStringLiteral("MAR"),
                      QStringLiteral("ABR"), QStringLiteral("MAY"), QStringLiteral("JUN")});
    chart->setSeries({{QStringLiteral("Fuerza"),
                       theme::color::red(),
                       {62.0, 67.0, 64.0, 73.0, 78.0, 86.0}}});

    chartLayout->addLayout(chartHeader);
    chartLayout->addWidget(chart, 1);

    auto *insightsRow = new QHBoxLayout();
    insightsRow->setSpacing(16);
    insightsRow->addWidget(chartPanel, 2);
    insightsRow->addWidget(new PersonalRecordsPanel(content), 1);
    layout->addLayout(insightsRow);

    // --- Entrenamientos recientes ---
    auto *tablePanel = new QFrame(content);
    tablePanel->setObjectName(QStringLiteral("panel"));
    auto *tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(18, 16, 18, 16);
    tableLayout->setSpacing(12);

    auto *tableHeader = new QHBoxLayout();
    auto *tableTitle = new QLabel(QStringLiteral("Entrenamientos recientes"), tablePanel);
    tableTitle->setObjectName(QStringLiteral("panelTitle"));
    tableHeader->addWidget(tableTitle);
    tableHeader->addStretch(1);
    tableHeader->addWidget(theme::demoBadge(tablePanel));

    auto *table = new QTableWidget(tablePanel);
    theme::configureTable(table,
                          {QStringLiteral("Fecha"), QStringLiteral("Rutina"),
                           QStringLiteral("Ejercicio"), QStringLiteral("Peso"),
                           QStringLiteral("Repeticiones"), QStringLiteral("Acciones")},
                          38);
    table->setRowCount(4);

    const QString rows[4][5] = {
        {"2026-11-14", "Push", "Press de banca", "60 kg", "10"},
        {"2026-11-12", "Pull", "Dominadas", "—", "8"},
        {"2026-11-10", "Legs", "Sentadilla", "80 kg", "12"},
        {"2026-11-08", "Push", "Press inclinado", "40 kg", "10"},
    };
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 5; ++column) {
            table->setItem(row, column, new QTableWidgetItem(rows[row][column]));
        }
        const auto actions = theme::makeTableActions(table);
        connect(actions.edit, &QPushButton::clicked, content, []() {
            theme::showDemoNotice(nullptr, QStringLiteral("Editar registro: función pendiente."));
        });
        connect(actions.remove, &QPushButton::clicked, content, []() {
            theme::showDemoNotice(nullptr, QStringLiteral("Eliminar registro: función pendiente."));
        });
        table->setCellWidget(row, 5, actions.widget);
    }
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    table->setColumnWidth(5, 100);
    table->setMinimumHeight(216);

    tableLayout->addLayout(tableHeader);
    tableLayout->addWidget(table);
    layout->addWidget(tablePanel);

    layout->addStretch(1);
    return content;
}

void DashboardWidget::reloadProgressStats()
{
    if (m_manager && m_workoutsCard) {
        m_workoutsCard->setValue(QString::number(m_manager->estadisticas().totalEntrenamientos));
    }
}

} // namespace gymtrack
