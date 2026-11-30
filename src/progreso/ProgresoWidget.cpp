#include "ProgresoWidget.h"

#include "LineChartWidget.h"
#include "SectionHeader.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "WorkoutDialog.h"
#include "core/GymSession.h"
#include "services/ProgressExporter.h"
#include "services/ProgressStatistics.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDateEdit>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace gymtrack {
namespace {

constexpr int kLast7DaysChip = 0;
constexpr int kLast30DaysChip = 1;
constexpr int kAllChip = 2;
constexpr int kCustomChip = 3;
constexpr int kHistoryActionsColumn = 7;

QString chipLabel(int id)
{
    switch (id) {
    case kLast7DaysChip: return QStringLiteral("7 días");
    case kLast30DaysChip: return QStringLiteral("30 días");
    case kCustomChip: return QStringLiteral("Personalizado");
    default: return QStringLiteral("Todo");
    }
}

} // namespace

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
    connect(m_session, &core::GymSession::routinesChanged, this, &ProgresoWidget::refreshRoutines);
    refreshExercises();
    refreshRoutines();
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

    auto *filterPanel = new QFrame(content);
    filterPanel->setObjectName(QStringLiteral("panel"));
    auto *filterLayout = new QVBoxLayout(filterPanel);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    auto *chipRow = new QHBoxLayout;
    chipRow->setSpacing(8);
    auto *chipLabelText = new QLabel(QStringLiteral("Período"), filterPanel);
    chipLabelText->setObjectName(QStringLiteral("formLabel"));
    chipRow->addWidget(chipLabelText);
    m_filterGroup = new QButtonGroup(filterPanel);
    m_filterGroup->setExclusive(true);
    for (int id = 0; id <= kCustomChip; ++id) {
        auto *chip = new QPushButton(chipLabel(id), filterPanel);
        chip->setObjectName(QStringLiteral("filterChip"));
        chip->setCheckable(true);
        chip->setChecked(id == kAllChip);
        chip->setMinimumHeight(32);
        chip->setCursor(Qt::PointingHandCursor);
        m_filterGroup->addButton(chip, id);
        chipRow->addWidget(chip);
    }
    chipRow->addStretch(1);
    m_exportCsvButton = new StyledButton(QStringLiteral("Exportar CSV"), QStringLiteral("save"),
        QStringLiteral("ghostButton"), filterPanel, 16);
    m_exportCsvButton->setObjectName(QStringLiteral("exportProgressCsv"));
    m_exportCsvButton->setMinimumHeight(32);
    m_exportCsvButton->setToolTip(QStringLiteral("Exporta los entrenamientos filtrados a un archivo CSV"));
    m_exportCsvButton->setEnabled(false);
    chipRow->addWidget(m_exportCsvButton);
    connect(m_filterGroup, &QButtonGroup::idClicked, this, &ProgresoWidget::applyQuickFilter);
    connect(m_exportCsvButton, &QPushButton::clicked, this, &ProgresoWidget::exportCsv);

    auto *controlsRow = new QHBoxLayout;
    controlsRow->setSpacing(12);
    m_from = new QDateEdit(QDate(1900, 1, 1), filterPanel);
    m_from->setObjectName(QStringLiteral("progressFrom"));
    m_to = new QDateEdit(QDate::currentDate(), filterPanel);
    m_to->setObjectName(QStringLiteral("progressTo"));
    for (auto *edit : {m_from, m_to}) {
        edit->setCalendarPopup(true);
        edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    }

    // Importante: este combo se crea antes que el de rutinas y que cualquier otro
    // QComboBox del widget para conservar el orden esperado por los tests.
    m_exerciseCombo = new QComboBox(filterPanel);
    m_exerciseCombo->setObjectName(QStringLiteral("progressExercise"));
    m_routineCombo = new QComboBox(filterPanel);
    m_routineCombo->setObjectName(QStringLiteral("progressRoutine"));

    auto *apply = new StyledButton(QStringLiteral("Aplicar filtros"), QStringLiteral("filter"),
        QStringLiteral("ghostButton"), filterPanel);
    auto *clear = new StyledButton(QStringLiteral("Limpiar filtros"), QStringLiteral("filter"),
        QStringLiteral("ghostButton"), filterPanel);
    clear->setObjectName(QStringLiteral("clearProgressFilters"));

    auto *fromLabel = new QLabel(QStringLiteral("Desde"), filterPanel);
    fromLabel->setObjectName(QStringLiteral("formLabel"));
    auto *toLabel = new QLabel(QStringLiteral("Hasta"), filterPanel);
    toLabel->setObjectName(QStringLiteral("formLabel"));
    controlsRow->addWidget(fromLabel);
    controlsRow->addWidget(m_from);
    controlsRow->addWidget(toLabel);
    controlsRow->addWidget(m_to);
    controlsRow->addWidget(m_routineCombo, 1);
    controlsRow->addWidget(m_exerciseCombo, 1);
    controlsRow->addWidget(apply);
    controlsRow->addWidget(clear);

    filterLayout->addLayout(chipRow);
    filterLayout->addLayout(controlsRow);
    layout->addWidget(filterPanel);

    connect(apply, &QPushButton::clicked, this, &ProgresoWidget::refresh);
    connect(clear, &QPushButton::clicked, this, &ProgresoWidget::clearFilters);
    connect(m_exerciseCombo, &QComboBox::currentIndexChanged, this, &ProgresoWidget::refresh);
    connect(m_routineCombo, &QComboBox::currentIndexChanged, this, &ProgresoWidget::refresh);
    connect(m_from, &QDateEdit::dateChanged, this, &ProgresoWidget::onDateFilterChanged);
    connect(m_to, &QDateEdit::dateChanged, this, &ProgresoWidget::onDateFilterChanged);

    m_hint = new QLabel(content);
    m_hint->setObjectName(QStringLiteral("progressHint"));
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);

    auto *stats = new QHBoxLayout;
    m_count = new StatCard(QStringLiteral("Entrenamientos registrados"), QStringLiteral("0"), QStringLiteral("activity"), content);
    m_count->setObjectName(QStringLiteral("progressCount"));
    m_max = new StatCard(QStringLiteral("Peso máximo real"), QStringLiteral("—"), QStringLiteral("target"), content);
    m_max->setObjectName(QStringLiteral("progressMax"));
    m_volume = new StatCard(QStringLiteral("Volumen total (kg × reps)"), QStringLiteral("0"), QStringLiteral("dumbbell"), content);
    m_volume->setObjectName(QStringLiteral("progressVolume"));
    m_days = new StatCard(QStringLiteral("Días con sesiones"), QStringLiteral("0"), QStringLiteral("calendar"), content);
    m_days->setObjectName(QStringLiteral("progressDays"));
    for (auto *card : {m_count, m_max, m_volume, m_days}) stats->addWidget(card, 1);
    layout->addLayout(stats);

    auto addEmptyState = [&](const QString &message) {
        auto *label = new QLabel(message, content);
        label->setObjectName(QStringLiteral("emptyStateLabel"));
        label->setWordWrap(true);
        label->hide();
        layout->addWidget(label);
        return label;
    };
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

    m_historyEmpty = addEmptyState(QStringLiteral(
        "No hay entrenamientos en este período. Ajusta los filtros o registra una sesión."));
    m_history = addTable(QStringLiteral("Historial · una fila por entrenamiento"),
        {QStringLiteral("Fecha"), QStringLiteral("Rutina"), QStringLiteral("Ejercicios"),
         QStringLiteral("Series"), QStringLiteral("Repeticiones"), QStringLiteral("Peso (kg)"),
         QStringLiteral("Volumen"), QStringLiteral("Acciones")},
        QStringLiteral("progressHistory"));
    m_chart = new LineChartWidget(content);
    layout->addWidget(m_chart);

    m_recordsEmpty = addEmptyState(QStringLiteral("Sin récords en el período seleccionado."));
    m_records = addTable(QStringLiteral("Máximos por ejercicio · período seleccionado"),
        {QStringLiteral("Ejercicio"), QStringLiteral("Peso máximo"), QStringLiteral("Reps"), QStringLiteral("Fecha")},
        QStringLiteral("progressRecords"));

    m_frequencyEmpty = addEmptyState(QStringLiteral("Sin días entrenados en el período seleccionado."));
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

void ProgresoWidget::refreshRoutines()
{
    const QString selected = m_routineCombo->currentData().toString();
    const QSignalBlocker blocker(m_routineCombo);
    m_routineCombo->clear();
    m_routineCombo->addItem(QStringLiteral("Todas las rutinas"), QString());
    for (const auto &routine : m_session->routines()) {
        m_routineCombo->addItem(routine.name, routine.id);
    }
    const int index = m_routineCombo->findData(selected);
    m_routineCombo->setCurrentIndex(index < 0 ? 0 : index);
}

void ProgresoWidget::applyQuickFilter(int id)
{
    if (id < kLast7DaysChip || id > kCustomChip) return;
    if (id == kCustomChip) {
        // El chip ya quedó marcado; solo hay que recalcular con las fechas actuales.
        refresh();
        return;
    }
    const QDate today = QDate::currentDate();
    QDate from = QDate(1900, 1, 1);
    if (id == kLast7DaysChip) from = today.addDays(-7);
    if (id == kLast30DaysChip) from = today.addDays(-30);
    {
        const QSignalBlocker fromBlocker(m_from);
        const QSignalBlocker toBlocker(m_to);
        m_from->setDate(from);
        m_to->setDate(today);
    }
    refresh();
}

void ProgresoWidget::onDateFilterChanged()
{
    if (m_filterGroup) {
        const QSignalBlocker blocker(m_filterGroup);
        auto *custom = m_filterGroup->button(kCustomChip);
        if (custom && !custom->isChecked()) custom->setChecked(true);
    }
    refresh();
}

void ProgresoWidget::clearFilters()
{
    {
        const QSignalBlocker fromBlocker(m_from);
        const QSignalBlocker toBlocker(m_to);
        const QSignalBlocker exerciseBlocker(m_exerciseCombo);
        const QSignalBlocker routineBlocker(m_routineCombo);
        const QSignalBlocker chipBlocker(m_filterGroup);
        m_from->setDate(QDate(1900, 1, 1));
        m_to->setDate(QDate::currentDate());
        m_exerciseCombo->setCurrentIndex(0);
        m_routineCombo->setCurrentIndex(0);
        if (auto *all = m_filterGroup->button(kAllChip)) all->setChecked(true);
    }
    refresh();
}

void ProgresoWidget::refresh()
{
    const QString selectedExercise = m_exerciseCombo->currentData().toString();
    const QString selectedRoutine = m_routineCombo->currentData().toString();
    QString previouslySelected;
    if (m_history->currentRow() >= 0) {
        if (auto *item = m_history->item(m_history->currentRow(), 0)) {
            previouslySelected = item->data(Qt::UserRole).toString();
        }
    }

    services::ProgressFilter filter;
    filter.from = m_from->date();
    filter.to = m_to->date();
    filter.exerciseId = selectedExercise;
    filter.routineId = selectedRoutine;
    // Única llamada a filterWorkouts: todas las vistas comparten este conjunto.
    m_visibleWorkouts = services::filterWorkouts(m_session->workouts(), filter);
    if (m_exportCsvButton) {
        m_exportCsvButton->setEnabled(!m_visibleWorkouts.isEmpty());
    }
    const auto summary = services::summarize(m_visibleWorkouts);

    m_count->setValue(QString::number(summary.workoutCount));
    m_max->setValue(summary.workoutCount ? services::formatKg(summary.maximumWeightGrams) : QStringLiteral("—"));
    m_volume->setValue(services::formatVolume(summary.volumeGramReps));
    m_days->setValue(QString::number(summary.sessionsPerDay.size()));

    const QString clarity = QStringLiteral(
        "Carga externa real (kg), sin estimaciones de 1RM. Editar/eliminar afecta al entrenamiento completo.");
    const QString exerciseScope = selectedExercise.isEmpty()
        ? QStringLiteral("Todos los ejercicios") : m_exerciseCombo->currentText();
    if (m_from->date() > m_to->date()) {
        m_hint->setText(QStringLiteral("La fecha inicial debe ser anterior o igual a la final. ") + clarity);
    } else if (m_visibleWorkouts.isEmpty()) {
        m_hint->setText(QStringLiteral("Sin registros en este período. Registra un entrenamiento o cambia los filtros. ") + clarity);
    } else {
        const QString routine = summary.mostUsedRoutine.isEmpty()
            ? QStringLiteral("Entrenamiento libre") : summary.mostUsedRoutine;
        m_hint->setText(QStringLiteral("Ejercicio: %1 · rutina más utilizada: %2. ")
                            .arg(exerciseScope, routine) + clarity);
    }

    m_history->setRowCount(0);
    for (const auto &workout : m_visibleWorkouts) {
        const int row = m_history->rowCount();
        m_history->insertRow(row);
        int sets = 0;
        int reps = 0;
        qint64 maximum = 0;
        for (const auto &exercise : workout.exercises) {
            for (const auto &set : exercise.sets) {
                ++sets;
                reps += set.reps;
                maximum = qMax(maximum, set.weightGrams);
            }
        }
        const QStringList values{
            workout.date.toString(Qt::ISODate),
            workout.routineName.isEmpty() ? QStringLiteral("Entrenamiento libre") : workout.routineName,
            QString::number(workout.exercises.size()),
            QString::number(sets),
            QString::number(reps),
            services::formatKg(maximum),
            services::formatVolume(services::workoutVolumeGramReps(workout))};
        for (int col = 0; col < values.size(); ++col) {
            m_history->setItem(row, col, new QTableWidgetItem(values.at(col)));
        }
        m_history->item(row, 0)->setData(Qt::UserRole, workout.id);
        const auto actions = theme::makeWorkoutActions(m_history);
        auto *detail = actions.detail;
        detail->setAccessibleName(QStringLiteral("Ver detalle"));
        actions.edit->setAccessibleName(QStringLiteral("Editar entrenamiento"));
        actions.remove->setAccessibleName(QStringLiteral("Eliminar entrenamiento"));
        detail->setToolTip(m_expandedWorkouts.contains(workout.id)
            ? QStringLiteral("Ocultar detalle") : QStringLiteral("Ver detalle"));
        connect(detail, &QPushButton::clicked, this, [this, id = workout.id, button = detail]() {
            toggleWorkoutDetail(id, button);
        });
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
            if (!m_session->removeWorkout(id)) {
                QMessageBox::warning(this, QStringLiteral("No se pudo eliminar"), m_session->lastError());
            }
        });
        m_history->setCellWidget(row, kHistoryActionsColumn, actions.widget);
        if (m_expandedWorkouts.contains(workout.id)) insertWorkoutDetails(row + 1, workout);
    }
    m_historyEmpty->setVisible(m_visibleWorkouts.isEmpty());
    selectWorkoutRow(previouslySelected);

    m_records->setRowCount(summary.records.size());
    int row = 0;
    for (auto it = summary.records.cbegin(); it != summary.records.cend(); ++it) {
        const auto &record = it.value();
        m_records->setItem(row, 0, new QTableWidgetItem(record.name));
        m_records->setItem(row, 1, new QTableWidgetItem(services::formatKg(record.weightGrams)));
        m_records->setItem(row, 2, new QTableWidgetItem(QString::number(record.reps)));
        m_records->setItem(row++, 3, new QTableWidgetItem(record.date.toString(Qt::ISODate)));
    }
    m_recordsEmpty->setVisible(summary.records.isEmpty());

    m_frequency->setRowCount(summary.sessionsPerDay.size());
    row = 0;
    for (auto it = summary.sessionsPerDay.cbegin(); it != summary.sessionsPerDay.cend(); ++it) {
        m_frequency->setItem(row, 0, new QTableWidgetItem(it.key().toString(Qt::ISODate)));
        m_frequency->setItem(row++, 1, new QTableWidgetItem(QString::number(it.value())));
    }
    m_frequencyEmpty->setVisible(summary.sessionsPerDay.isEmpty());

    const auto points = selectedExercise.isEmpty()
        ? summary.volumePerDay : summary.weightPerExercise.value(selectedExercise);
    QStringList labels;
    QVector<double> values;
    for (auto it = points.cbegin(); it != points.cend(); ++it) {
        labels.append(it.key().toString(QStringLiteral("dd/MM")));
        values.append(it.value() / 1000.0);
    }
    const QString title = selectedExercise.isEmpty()
        ? QStringLiteral("Volumen diario (kg × reps)") : QStringLiteral("Peso máximo diario (kg)");
    QStringList scope{chipLabel(m_filterGroup ? m_filterGroup->checkedId() : kAllChip)};
    if (!selectedRoutine.isEmpty()) scope.append(m_routineCombo->currentText());
    if (!selectedExercise.isEmpty()) scope.append(m_exerciseCombo->currentText());
    m_chart->setLabels(labels);
    m_chart->setSeries({{title, theme::color::red(), values}});
    m_chart->setCaption(title + QStringLiteral(" · ") + scope.join(QStringLiteral(" · ")));
}

void ProgresoWidget::insertWorkoutDetails(int row, const core::Workout &workout)
{
    for (const auto &exercise : workout.exercises) {
        for (const auto &set : exercise.sets) {
            m_history->insertRow(row);
            const QStringList values{
                QString(),
                QStringLiteral("↳ Ejercicio: ") + exercise.exerciseName,
                QStringLiteral("Serie %1").arg(set.number),
                QString(),
                QString::number(set.reps),
                services::formatKg(set.weightGrams),
                services::formatVolume(set.weightGrams * set.reps)};
            for (int col = 0; col < values.size(); ++col) {
                auto *item = new QTableWidgetItem(values.at(col));
                item->setData(Qt::UserRole, workout.id);
                item->setData(Qt::UserRole + 1, QStringLiteral("detail"));
                m_history->setItem(row, col, item);
            }
            ++row;
        }
    }
}

void ProgresoWidget::toggleWorkoutDetail(const QString &workoutId, QPushButton *button)
{
    int groupRow = -1;
    for (int row = 0; row < m_history->rowCount(); ++row) {
        auto *item = m_history->item(row, 0);
        if (!item || item->data(Qt::UserRole).toString() != workoutId) continue;
        if (item->data(Qt::UserRole + 1).toString().isEmpty()) {
            groupRow = row;
            break;
        }
    }
    if (groupRow < 0) return;

    if (m_expandedWorkouts.contains(workoutId)) {
        m_expandedWorkouts.remove(workoutId);
        int row = groupRow + 1;
        while (row < m_history->rowCount()) {
            auto *item = m_history->item(row, 0);
            if (!item || item->data(Qt::UserRole).toString() != workoutId
                || item->data(Qt::UserRole + 1).toString() != QStringLiteral("detail")) break;
            m_history->removeRow(row);
        }
        if (button) button->setToolTip(QStringLiteral("Ver detalle"));
    } else {
        m_expandedWorkouts.insert(workoutId);
        for (const auto &workout : m_visibleWorkouts) {
            if (workout.id == workoutId) {
                insertWorkoutDetails(groupRow + 1, workout);
                break;
            }
        }
        if (button) button->setToolTip(QStringLiteral("Ocultar detalle"));
    }
    m_history->setCurrentCell(groupRow, 0);
}

void ProgresoWidget::selectWorkoutRow(const QString &workoutId)
{
    if (workoutId.isEmpty()) return;
    for (int row = 0; row < m_history->rowCount(); ++row) {
        auto *item = m_history->item(row, 0);
        if (!item || item->data(Qt::UserRole).toString() != workoutId) continue;
        if (item->data(Qt::UserRole + 1).toString().isEmpty()) {
            m_history->setCurrentCell(row, 0);
            return;
        }
    }
}

void ProgresoWidget::openWorkoutDialog()
{
    WorkoutDialog dialog(m_session, this);
    dialog.exec();
}

void ProgresoWidget::exportCsv()
{
    if (m_visibleWorkouts.isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Exportar CSV"),
                                 QStringLiteral("No hay entrenamientos filtrados para exportar."));
        return;
    }

    const QString suggestedName = QStringLiteral("gymtrack_progreso_%1.csv")
            .arg(QDate::currentDate().toString(Qt::ISODate));
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Exportar historial a CSV"),
        suggestedName,
        QStringLiteral("Archivos CSV (*.csv);;Todos los archivos (*)"));
    if (filePath.isEmpty()) {
        return;
    }

    QString error;
    if (!services::ProgressExporter::exportToCsvFile(filePath, m_visibleWorkouts, &error)) {
        QMessageBox::warning(this, QStringLiteral("Error al exportar"), error);
        return;
    }

    QMessageBox::information(
        this,
        QStringLiteral("Exportación completada"),
        QStringLiteral("Se exportaron %1 entrenamiento(s) a:\n%2")
            .arg(m_visibleWorkouts.size())
            .arg(filePath));
}

} // namespace gymtrack
