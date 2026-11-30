#include "DashboardWidget.h"

#include "DashboardBanner.h"
#include "LineChartWidget.h"
#include "PersonalRecordsPanel.h"
#include "RoutineCard.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "core/GymSession.h"
#include "services/ProgressStatistics.h"

#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>
#include <QVBoxLayout>

namespace gymtrack {

DashboardWidget::DashboardWidget(QWidget *parent) : DashboardWidget(nullptr, parent) {}

DashboardWidget::DashboardWidget(core::GymSession *session, QWidget *parent)
    : QWidget(parent), m_session(session)
{
    if (!m_session) m_session = new core::GymSession(this);
    auto *root = new QVBoxLayout(this);
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(buildContent());
    root->addWidget(scroll);
    connect(m_session, &core::GymSession::workoutsChanged, this, &DashboardWidget::refresh);
    connect(m_session, &core::GymSession::routinesChanged, this, &DashboardWidget::refresh);
    connect(m_session, &core::GymSession::exercisesChanged, this, &DashboardWidget::refresh);
    refresh();
}

QWidget *DashboardWidget::buildContent()
{
    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);
    layout->addWidget(new DashboardBanner(content));

    auto *statsPanel = new QWidget(content);
    statsPanel->setObjectName(QStringLiteral("dashboardStats"));
    auto *stats = new QHBoxLayout(statsPanel);
    stats->setContentsMargins(0, 0, 0, 0);
    stats->setSpacing(14);
    m_exercises = new StatCard(QStringLiteral("Ejercicios activos"), QStringLiteral("0"),
        QStringLiteral("dumbbell"), statsPanel, QStringLiteral("red"), QStringLiteral(":/images/stat-equipment.jpg"), QStringLiteral("photo"));
    m_routines = new StatCard(QStringLiteral("Rutinas creadas"), QStringLiteral("0"),
        QStringLiteral("calendar"), statsPanel, QStringLiteral("orange"));
    m_workouts = new StatCard(QStringLiteral("Entrenamientos realizados"), QStringLiteral("0"),
        QStringLiteral("activity"), statsPanel);
    m_workouts->setObjectName(QStringLiteral("dashboardWorkoutCount"));
    for (auto *card : {m_exercises, m_routines, m_workouts}) stats->addWidget(card, 1);
    layout->addWidget(statsPanel);

    auto *quickTitle = new QLabel(QStringLiteral("ACCESOS RÁPIDOS"), content);
    quickTitle->setObjectName(QStringLiteral("quickActionsTitle"));
    layout->addWidget(quickTitle);

    auto *quickPanel = new QWidget(content);
    quickPanel->setObjectName(QStringLiteral("quickActions"));
    auto *quickLayout = new QHBoxLayout(quickPanel);
    quickLayout->setContentsMargins(0, 0, 0, 0);
    quickLayout->setSpacing(10);

    auto *explore = new StyledButton(QStringLiteral("Explorar ejercicios"), QStringLiteral("dumbbell"),
        QStringLiteral("ghostButton"), quickPanel);
    explore->setObjectName(QStringLiteral("dashboardExplore"));
    explore->setToolTip(QStringLiteral("Abrir el catálogo de ejercicios"));
    connect(explore, &QPushButton::clicked, this, [this]() { emit screenRequested(1); });

    auto *createRoutine = new StyledButton(QStringLiteral("Crear rutina"), QStringLiteral("calendar"),
        QStringLiteral("ghostButton"), quickPanel);
    createRoutine->setObjectName(QStringLiteral("dashboardCreateRoutine"));
    createRoutine->setToolTip(QStringLiteral("Abrir el constructor de rutinas"));
    connect(createRoutine, &QPushButton::clicked, this, [this]() { emit screenRequested(2); });

    auto *progress = new StyledButton(QStringLiteral("Registrar o ver progreso"), QStringLiteral("activity"),
        QStringLiteral("primaryButton"), quickPanel);
    progress->setObjectName(QStringLiteral("dashboardProgress"));
    progress->setToolTip(QStringLiteral("Registrar entrenamientos y consultar el historial"));
    connect(progress, &QPushButton::clicked, this, [this]() { emit screenRequested(3); });

    for (StyledButton *button : {explore, createRoutine, progress}) {
        button->setMinimumHeight(40);
        quickLayout->addWidget(button, 1);
    }
    layout->addWidget(quickPanel);

    auto *routinesHeader = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("Mis rutinas"), content);
    title->setObjectName(QStringLiteral("sectionTitle"));
    auto *routinesButton = new StyledButton(QStringLiteral("Ver todas"), QStringLiteral("chevron-right"),
        QStringLiteral("linkButton"), content);
    connect(routinesButton, &QPushButton::clicked, this, [this]() { emit screenRequested(2); });
    routinesHeader->addWidget(title);
    routinesHeader->addStretch(1);
    routinesHeader->addWidget(routinesButton, 0, Qt::AlignBottom);
    layout->addLayout(routinesHeader);

    m_routineCards = new QHBoxLayout;
    layout->addLayout(m_routineCards);

    auto *insightsTitle = new QLabel(QStringLiteral("Resumen de actividad · datos reales"), content);
    insightsTitle->setObjectName(QStringLiteral("sectionSubtitle"));
    layout->addWidget(insightsTitle);

    auto *insights = new QHBoxLayout;
    m_chart = new LineChartWidget(content);
    m_chart->setCaption(QStringLiteral("Volumen diario (kg × reps) · fechas registradas"));
    m_records = new PersonalRecordsPanel(content);
    insights->addWidget(m_chart, 2);
    insights->addWidget(m_records, 1);
    layout->addLayout(insights);

    auto *recentHeader = new QHBoxLayout;
    auto *recent = new QLabel(QStringLiteral("Entrenamientos recientes"), content);
    recent->setObjectName(QStringLiteral("panelTitle"));
    auto *history = new StyledButton(QStringLiteral("Ver historial"), QStringLiteral("chevron-right"),
        QStringLiteral("linkButton"), content);
    connect(history, &QPushButton::clicked, this, [this]() { emit screenRequested(3); });
    recentHeader->addWidget(recent);
    recentHeader->addStretch(1);
    recentHeader->addWidget(history, 0, Qt::AlignBottom);
    layout->addLayout(recentHeader);

    m_recent = new QTableWidget(content);
    m_recent->setObjectName(QStringLiteral("dashboardRecent"));
    theme::configureTable(m_recent, {QStringLiteral("Fecha"), QStringLiteral("Rutina"),
        QStringLiteral("Ejercicios"), QStringLiteral("Series")}, 40);
    m_recent->setMinimumHeight(210);
    layout->addWidget(m_recent);
    layout->addStretch();
    return content;
}

void DashboardWidget::refresh()
{
    const auto &workouts = m_session->workouts();
    const auto summary = services::summarize(workouts);
    m_exercises->setValue(QString::number(m_session->filterExercises().size()));
    m_routines->setValue(QString::number(m_session->routineCount()));
    m_workouts->setValue(QString::number(summary.workoutCount));
    while (auto *item = m_routineCards->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    if (m_session->routines().isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("Aún no tienes rutinas. Usa «Crear rutina» en accesos rápidos."), this);
        empty->setObjectName(QStringLiteral("emptyStateLabel"));
        empty->setWordWrap(true);
        m_routineCards->addWidget(empty, 1);
    }
    int count = 0;
    for (const auto &routine : m_session->routines()) {
        if (++count > 3) break;
        const auto appearance = core::RoutineCatalog::presentationFor(routine);
        auto *card = new RoutineCard(routine.name, routine.description, appearance.iconKey,
            this, appearance.accent, appearance.imagePath);
        m_routineCards->addWidget(card, 1);
        connect(card, &RoutineCard::clicked, this, [this]() { emit screenRequested(2); });
    }
    m_records->setRecords(summary.records);
    QStringList labels;
    QVector<double> values;
    for (auto it = summary.volumePerDay.cbegin(); it != summary.volumePerDay.cend(); ++it) {
        labels.append(it.key().toString(Qt::ISODate));
        values.append(it.value() / 1000.0);
    }
    m_chart->setLabels(labels);
    m_chart->setSeries({{QStringLiteral("Volumen"), theme::color::red(), values}});
    m_recent->setRowCount(qMin(5, int(workouts.size())));
    for (int row = 0; row < m_recent->rowCount(); ++row) {
        const auto &workout = workouts[row];
        int sets = 0;
        for (const auto &exercise : workout.exercises) sets += exercise.sets.size();
        const QStringList cells{workout.date.toString(Qt::ISODate), workout.routineName,
            QString::number(workout.exercises.size()), QString::number(sets)};
        for (int col = 0; col < cells.size(); ++col) m_recent->setItem(row, col, new QTableWidgetItem(cells[col]));
    }
}

} // namespace gymtrack
