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
    auto *stats = new QHBoxLayout;
    m_exercises = new StatCard(QStringLiteral("Ejercicios activos"), QStringLiteral("0"),
        QStringLiteral("dumbbell"), content, QStringLiteral("red"), QStringLiteral(":/images/stat-equipment.jpg"), QStringLiteral("photo"));
    m_routines = new StatCard(QStringLiteral("Rutinas creadas"), QStringLiteral("0"),
        QStringLiteral("calendar"), content, QStringLiteral("orange"));
    m_workouts = new StatCard(QStringLiteral("Entrenamientos realizados"), QStringLiteral("0"),
        QStringLiteral("activity"), content);
    m_workouts->setObjectName(QStringLiteral("dashboardWorkoutCount"));
    for (auto *card : {m_exercises, m_routines, m_workouts}) stats->addWidget(card, 1);
    layout->addLayout(stats);
    auto *title = new QLabel(QStringLiteral("Mis rutinas"), content);
    title->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(title);
    auto *routinesButton = new StyledButton(QStringLiteral("Gestionar rutinas"), QStringLiteral("calendar"),
        QStringLiteral("ghostButton"), content);
    connect(routinesButton, &QPushButton::clicked, this, [this]() { emit screenRequested(2); });
    layout->addWidget(routinesButton);
    m_routineCards = new QHBoxLayout;
    layout->addLayout(m_routineCards);
    auto *insights = new QHBoxLayout;
    m_chart = new LineChartWidget(content);
    m_chart->setCaption(QStringLiteral("Volumen diario (kg × reps) · fechas registradas"));
    m_records = new PersonalRecordsPanel(content);
    insights->addWidget(m_chart, 2);
    insights->addWidget(m_records, 1);
    layout->addLayout(insights);
    auto *recent = new QLabel(QStringLiteral("Entrenamientos recientes"), content);
    recent->setObjectName(QStringLiteral("panelTitle"));
    layout->addWidget(recent);
    m_recent = new QTableWidget(content);
    m_recent->setObjectName(QStringLiteral("dashboardRecent"));
    theme::configureTable(m_recent, {QStringLiteral("Fecha"), QStringLiteral("Rutina"),
        QStringLiteral("Ejercicios"), QStringLiteral("Series")}, 40);
    m_recent->setMinimumHeight(210);
    layout->addWidget(m_recent);
    auto *progress = new StyledButton(QStringLiteral("Ver historial y registrar entrenamiento"),
        QStringLiteral("activity"), QStringLiteral("primaryButton"), content);
    connect(progress, &QPushButton::clicked, this, [this]() { emit screenRequested(3); });
    layout->addWidget(progress);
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
        m_routineCards->addWidget(new QLabel(QStringLiteral("Crea una rutina o importa una plantilla desde Rutinas."), this));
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
