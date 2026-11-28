#include "ProgresoWidget.h"

#include "LineChartWidget.h"
#include "SectionHeader.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "WorkoutDialog.h"
#include "core/GymSession.h"
#include "services/ProgressStatistics.h"

#include <QComboBox>
#include <QDateEdit>
#include <QLabel>
#include <QMessageBox>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace gymtrack {

ProgresoWidget::ProgresoWidget(core::GymSession *session, QWidget *parent)
    : QWidget(parent), m_session(session)
{
    if (!m_session) m_session = new core::GymSession(this);
    auto *root = new QVBoxLayout(this);
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(buildContent());
    root->addWidget(scroll);
    connect(m_session, &core::GymSession::workoutsChanged, this, [this]() {
        refreshExercises();
        refresh();
    });
    connect(m_session, &core::GymSession::exercisesChanged, this, &ProgresoWidget::refreshExercises);
    refreshExercises();
    refresh();
}

QWidget *ProgresoWidget::buildContent()
{
    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);
    auto *header = new SectionHeader(QStringLiteral("Mi progreso"),
        QStringLiteral("Historial real · peso externo realizado, sin estimaciones de 1RM"),
        QStringLiteral("+ Registrar entrenamiento"), QStringLiteral("plus"), content);
    connect(header->actionButton(), &QPushButton::clicked, this, &ProgresoWidget::openWorkoutDialog);
    layout->addWidget(header);
    auto *filters = new QHBoxLayout;
    m_from = new QDateEdit(QDate(1900, 1, 1), content);
    m_from->setObjectName(QStringLiteral("progressFrom"));
    m_to = new QDateEdit(QDate::currentDate(), content);
    m_to->setObjectName(QStringLiteral("progressTo"));
    for (auto *edit : {m_from, m_to}) {
        edit->setCalendarPopup(true);
        edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    }
    m_exerciseCombo = new QComboBox(content);
    m_exerciseCombo->setObjectName(QStringLiteral("progressExercise"));
    auto *apply = new StyledButton(QStringLiteral("Aplicar filtros"), QStringLiteral("filter"),
        QStringLiteral("ghostButton"), content);
    filters->addWidget(new QLabel(QStringLiteral("Desde"), content));
    filters->addWidget(m_from);
    filters->addWidget(new QLabel(QStringLiteral("Hasta"), content));
    filters->addWidget(m_to);
    filters->addWidget(m_exerciseCombo, 1);
    filters->addWidget(apply);
    layout->addLayout(filters);
    connect(apply, &QPushButton::clicked, this, &ProgresoWidget::refresh);
    connect(m_exerciseCombo, &QComboBox::currentIndexChanged, this, &ProgresoWidget::refresh);
    connect(m_from, &QDateEdit::dateChanged, this, &ProgresoWidget::refresh);
    connect(m_to, &QDateEdit::dateChanged, this, &ProgresoWidget::refresh);
    m_hint = new QLabel(content);
    m_hint->setObjectName(QStringLiteral("progressHint"));
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);
    auto *stats = new QHBoxLayout;
    m_count = new StatCard(QStringLiteral("Entrenamientos"), QStringLiteral("0"), QStringLiteral("activity"), content);
    m_count->setObjectName(QStringLiteral("progressCount"));
    m_max = new StatCard(QStringLiteral("Peso máximo realizado"), QStringLiteral("—"), QStringLiteral("target"), content);
    m_volume = new StatCard(QStringLiteral("Volumen (kg × reps)"), QStringLiteral("0"), QStringLiteral("dumbbell"), content);
    m_days = new StatCard(QStringLiteral("Días entrenados"), QStringLiteral("0"), QStringLiteral("calendar"), content);
    for (auto *card : {m_count, m_max, m_volume, m_days}) stats->addWidget(card, 1);
    layout->addLayout(stats);
    auto addTable = [&](const QString &title, const QStringList &columns, const QString &name) {
        auto *label = new QLabel(title, content);
        label->setObjectName(QStringLiteral("panelTitle"));
        layout->addWidget(label);
        auto *table = new QTableWidget(content);
        table->setObjectName(name);
        theme::configureTable(table, columns, 40);
        table->setMinimumHeight(200);
        layout->addWidget(table);
        return table;
    };
    m_history = addTable(QStringLiteral("Historial · una fila por serie"),
        {QStringLiteral("Fecha"), QStringLiteral("Rutina"), QStringLiteral("Ejercicio"),
         QStringLiteral("Serie"), QStringLiteral("Reps"), QStringLiteral("Peso"), QStringLiteral("Entrenamiento")},
        QStringLiteral("progressHistory"));
    m_chart = new LineChartWidget(content);
    layout->addWidget(m_chart);
    m_records = addTable(QStringLiteral("Máximos por ejercicio · período seleccionado"),
        {QStringLiteral("Ejercicio"), QStringLiteral("Peso máximo"), QStringLiteral("Fecha")}, QStringLiteral("progressRecords"));
    m_frequency = addTable(QStringLiteral("Frecuencia de entrenamiento"),
        {QStringLiteral("Fecha"), QStringLiteral("Sesiones")}, QStringLiteral("progressFrequency"));
    return content;
}

void ProgresoWidget::refreshExercises()
{
    const QString selected = m_exerciseCombo->currentData().toString();
    const QSignalBlocker blocker(m_exerciseCombo);
    m_exerciseCombo->clear();
    m_exerciseCombo->addItem(QStringLiteral("Todos los ejercicios"), QString());
    // Incluir archivados para poder consultar todo el historial.
    for (const auto &exercise : m_session->exercises()) {
        m_exerciseCombo->addItem(exercise.name + (exercise.archived ? QStringLiteral(" (archivado)") : QString()), exercise.id);
    }
    const int index = m_exerciseCombo->findData(selected);
    m_exerciseCombo->setCurrentIndex(index < 0 ? 0 : index);
}

void ProgresoWidget::refresh()
{
    const QString selected = m_exerciseCombo->currentData().toString();
    const auto workouts = services::filterWorkouts(m_session->workouts(), {m_from->date(), m_to->date(), selected});
    const auto summary = services::summarize(workouts);
    m_count->setValue(QString::number(summary.workoutCount));
    m_max->setValue(summary.workoutCount ? QStringLiteral("%1 kg").arg(summary.maximumWeightGrams / 1000.0, 0, 'f', 3) : QStringLiteral("—"));
    m_volume->setValue(QString::number(summary.volumeGramReps / 1000.0, 'f', 3));
    m_days->setValue(QString::number(summary.sessionsPerDay.size()));
    m_hint->setText(m_from->date() > m_to->date() ? QStringLiteral("La fecha inicial debe ser anterior o igual a la final.")
        : workouts.isEmpty() ? QStringLiteral("Sin registros en este período. Registra un entrenamiento o cambia los filtros.")
        : QStringLiteral("Rutina más utilizada: %1. Editar/eliminar afecta al entrenamiento completo.").arg(summary.mostUsedRoutine));
    m_history->setRowCount(0);
    for (const auto &workout : workouts) {
        for (const auto &exercise : workout.exercises) {
            for (const auto &set : exercise.sets) {
                const int row = m_history->rowCount();
                m_history->insertRow(row);
                const QStringList values{workout.date.toString(Qt::ISODate), workout.routineName,
                    exercise.exerciseName, QString::number(set.number), QString::number(set.reps),
                    QStringLiteral("%1 kg").arg(set.weightGrams / 1000.0, 0, 'f', 3)};
                for (int col = 0; col < values.size(); ++col) m_history->setItem(row, col, new QTableWidgetItem(values[col]));
                const auto actions = theme::makeTableActions(m_history);
                connect(actions.edit, &QPushButton::clicked, this, [this, id = workout.id]() {
                    const auto *stored = m_session->findWorkout(id);
                    if (!stored) return;
                    WorkoutDialog dialog(m_session, this, stored);
                    dialog.exec();
                });
                connect(actions.remove, &QPushButton::clicked, this, [this, id = workout.id]() {
                    if (QMessageBox::question(this, QStringLiteral("Eliminar entrenamiento"),
                        QStringLiteral("¿Eliminar permanentemente este entrenamiento y todas sus series?"),
                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
                    if (!m_session->removeWorkout(id)) QMessageBox::warning(this, QStringLiteral("No se pudo eliminar"), m_session->lastError());
                });
                m_history->setCellWidget(row, 6, actions.widget);
            }
        }
    }
    m_records->setRowCount(summary.records.size());
    int row = 0;
    for (const auto &record : summary.records) {
        m_records->setItem(row, 0, new QTableWidgetItem(record.name));
        m_records->setItem(row, 1, new QTableWidgetItem(QStringLiteral("%1 kg").arg(record.weightGrams / 1000.0, 0, 'f', 3)));
        m_records->setItem(row++, 2, new QTableWidgetItem(record.date.toString(Qt::ISODate)));
    }
    m_frequency->setRowCount(summary.sessionsPerDay.size());
    row = 0;
    for (auto it = summary.sessionsPerDay.cbegin(); it != summary.sessionsPerDay.cend(); ++it) {
        m_frequency->setItem(row, 0, new QTableWidgetItem(it.key().toString(Qt::ISODate)));
        m_frequency->setItem(row++, 1, new QTableWidgetItem(QString::number(it.value())));
    }
    const auto points = selected.isEmpty() ? summary.volumePerDay : summary.weightPerExercise.value(selected);
    QStringList labels;
    QVector<double> values;
    for (auto it = points.cbegin(); it != points.cend(); ++it) {
        labels.append(it.key().toString(Qt::ISODate));
        values.append(it.value() / 1000.0);
    }
    const QString title = selected.isEmpty() ? QStringLiteral("Volumen diario (kg × reps)") : QStringLiteral("Peso máximo diario (kg)");
    m_chart->setLabels(labels);
    m_chart->setSeries({{title, theme::color::red(), values}});
    m_chart->setCaption(title + QStringLiteral(" · fechas registradas"));
}

void ProgresoWidget::openWorkoutDialog()
{
    WorkoutDialog dialog(m_session, this);
    dialog.exec();
}

} // namespace gymtrack
