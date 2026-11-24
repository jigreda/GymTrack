#include "ProgresoWidget.h"

#include "LineChartWidget.h"
#include "SectionHeader.h"
#include "StatCard.h"
#include "StyledButton.h"
#include "Theme.h"
#include "WorkoutDialog.h"
#include "core/ExerciseCatalog.h"
#include "core/GestorProgreso.h"
#include "core/GymSession.h"
#include "core/ProgresoModels.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

ProgresoWidget::ProgresoWidget(core::GymSession *session,
                               core::GestorProgreso *manager,
                               QWidget *parent)
    : QWidget(parent)
    , m_session(session)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("mainBackground"));

    if (!m_manager) {
        // Pruebas de interfaz y uso sin gestor externo: base temporal en memoria.
        m_manager = new core::GestorProgreso(QStringLiteral(":memory:"),
                                              QString(), this);
    }
    connect(m_manager, &core::GestorProgreso::progresoChanged,
            this, &ProgresoWidget::reloadAll);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(buildContent());
    root->addWidget(scroll);

    reloadAll();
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

    // --- Estadísticas reales ---
    auto *statsRow = new QHBoxLayout();
    statsRow->setSpacing(16);
    m_totalCard = new StatCard(QStringLiteral("Entrenamientos realizados"),
                               QStringLiteral("0"), QStringLiteral("activity"),
                               content, QStringLiteral("red"),
                               QStringLiteral(":/images/hero-gym.jpg"), QStringLiteral("photo"));
    m_maxCard = new StatCard(QStringLiteral("Peso máximo registrado"),
                             QStringLiteral("—"), QStringLiteral("target"),
                             content, QStringLiteral("orange"),
                             QStringLiteral(":/images/stat-weights.jpg"), QStringLiteral("photo"));
    m_lastCard = new StatCard(QStringLiteral("Último entrenamiento"),
                              QStringLiteral("Sin registros"), QStringLiteral("calendar"),
                              content, QStringLiteral("red"), QString(), QStringLiteral("calendar"));
    statsRow->addWidget(m_totalCard, 1);
    statsRow->addWidget(m_maxCard, 1);
    statsRow->addWidget(m_lastCard, 1);
    layout->addLayout(statsRow);

    // --- Filtros del historial ---
    auto *filterPanel = new QFrame(content);
    filterPanel->setObjectName(QStringLiteral("panel"));
    auto *filterLayout = new QHBoxLayout(filterPanel);
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    m_fromDate = new QDateEdit(filterPanel);
    m_fromDate->setObjectName(QStringLiteral("formDate"));
    m_fromDate->setCalendarPopup(true);
    m_fromDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_fromDate->setDate(QDate(2000, 1, 1));

    m_toDate = new QDateEdit(filterPanel);
    m_toDate->setObjectName(QStringLiteral("formDate"));
    m_toDate->setCalendarPopup(true);
    m_toDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_toDate->setDate(QDate(2100, 12, 31));

    m_exerciseFilter = new QComboBox(filterPanel);
    m_exerciseFilter->setObjectName(QStringLiteral("formCombo"));
    m_exerciseFilter->addItem(QStringLiteral("Todos los ejercicios"));
    for (const core::Exercise &exercise : core::ExerciseCatalog::all()) {
        m_exerciseFilter->addItem(exercise.name, exercise.id);
    }

    auto *applyButton = new StyledButton(QStringLiteral("Aplicar filtros"),
                                         QStringLiteral("filter"), QStringLiteral("ghostButton"),
                                         filterPanel, 16);
    applyButton->setMinimumHeight(34);
    connect(applyButton, &QPushButton::clicked, this, &ProgresoWidget::applyFilters);

    auto *clearButton = new StyledButton(QStringLiteral("Limpiar filtros"),
                                         QStringLiteral("close"), QStringLiteral("ghostButton"),
                                         filterPanel, 16);
    clearButton->setMinimumHeight(34);
    connect(clearButton, &QPushButton::clicked, this, &ProgresoWidget::clearFilters);

    filterLayout->addWidget(new QLabel(QStringLiteral("Desde"), filterPanel));
    filterLayout->addWidget(m_fromDate);
    filterLayout->addWidget(new QLabel(QStringLiteral("Hasta"), filterPanel));
    filterLayout->addWidget(m_toDate);
    filterLayout->addWidget(m_exerciseFilter, 1);
    filterLayout->addWidget(applyButton);
    filterLayout->addWidget(clearButton);
    layout->addWidget(filterPanel);

    // --- Historial real ---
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
    auto *historyHint = new QLabel(QStringLiteral("Ordenado por fecha descendente · SQLite"),
                                   historyPanel);
    historyHint->setObjectName(QStringLiteral("mutedLabel"));
    historyHeader->addWidget(historyHint);

    m_historyTable = new QTableWidget(historyPanel);
    theme::configureTable(m_historyTable,
                          {QStringLiteral("Fecha"), QStringLiteral("Rutina"),
                           QStringLiteral("Ejercicio"), QStringLiteral("Series realizadas"),
                           QStringLiteral("Repeticiones"), QStringLiteral("Peso"),
                           QStringLiteral("Acciones")},
                          38);
    m_historyTable->setMinimumHeight(216);

    historyLayout->addLayout(historyHeader);
    historyLayout->addWidget(m_historyTable);
    layout->addWidget(historyPanel);

    // --- Evolución real ---
    auto *evolutionPanel = new QFrame(content);
    evolutionPanel->setObjectName(QStringLiteral("panel"));
    auto *evolutionLayout = new QVBoxLayout(evolutionPanel);
    evolutionLayout->setContentsMargins(18, 16, 18, 16);
    evolutionLayout->setSpacing(12);

    auto *evolutionHeader = new QHBoxLayout();
    auto *evolutionTitle = new QLabel(QStringLiteral("Evolución del entrenamiento"), evolutionPanel);
    evolutionTitle->setObjectName(QStringLiteral("panelTitle"));
    auto *evolutionHint = new QLabel(QStringLiteral("Peso máximo por sesión · datos reales"),
                                     evolutionPanel);
    evolutionHint->setObjectName(QStringLiteral("mutedLabel"));
    evolutionHeader->addWidget(evolutionTitle);
    evolutionHeader->addWidget(evolutionHint);
    evolutionHeader->addStretch(1);

    auto *evolutionRow = new QHBoxLayout();
    evolutionRow->setSpacing(16);

    m_chart = new LineChartWidget(evolutionPanel);
    m_chart->setCaption(QStringLiteral("DATOS REALES"));
    m_chart->setMinimumWidth(360);

    m_evolutionTable = new QTableWidget(evolutionPanel);
    theme::configureTable(m_evolutionTable,
                          {QStringLiteral("Fecha"), QStringLiteral("Ejercicio"),
                           QStringLiteral("Peso máximo")},
                          36);
    m_evolutionTable->setMinimumWidth(300);

    evolutionRow->addWidget(m_chart, 3);
    evolutionRow->addWidget(m_evolutionTable, 2);

    evolutionLayout->addLayout(evolutionHeader);
    evolutionLayout->addLayout(evolutionRow, 1);
    layout->addWidget(evolutionPanel);
    layout->addStretch(1);

    return content;
}

void ProgresoWidget::openWorkoutDialog()
{
    WorkoutDialog dialog(m_session, m_manager, this);
    dialog.exec();
    reloadAll();
}

void ProgresoWidget::editWorkout(int id)
{
    WorkoutDialog dialog(m_session, m_manager, id, this);
    dialog.exec();
    reloadAll();
}

void ProgresoWidget::removeWorkout(int id)
{
    const auto answer = QMessageBox::question(
        this, QStringLiteral("GymTrack"),
        QStringLiteral("¿Eliminar este entrenamiento y todas sus series?"),
        QMessageBox::Yes | QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    QString error;
    if (!m_manager->eliminar(id, &error)) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             error.isEmpty() ? m_manager->lastError() : error);
    }
}

void ProgresoWidget::applyFilters()
{
    QString error;
    core::FiltrosProgreso filtros;
    filtros.desde = m_fromDate->date();
    filtros.hasta = m_toDate->date();
    filtros.ejercicioId = m_exerciseFilter->currentIndex() > 0
            ? m_exerciseFilter->currentData().toString()
            : QString();
    if (!filtros.esValido(&error)) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"), error);
        return;
    }
    reloadHistory();
    reloadEvolution();
}

void ProgresoWidget::clearFilters()
{
    m_fromDate->setDate(QDate(2000, 1, 1));
    m_toDate->setDate(QDate(2100, 12, 31));
    m_exerciseFilter->setCurrentIndex(0);
    reloadHistory();
    reloadEvolution();
}

void ProgresoWidget::reloadAll()
{
    reloadStats();
    reloadHistory();
    reloadEvolution();
}

void ProgresoWidget::reloadHistory()
{
    core::FiltrosProgreso filtros;
    filtros.desde = m_fromDate->date();
    filtros.hasta = m_toDate->date();
    filtros.ejercicioId = m_exerciseFilter->currentIndex() > 0
            ? m_exerciseFilter->currentData().toString()
            : QString();
    const QVector<core::FilaHistorial> filas = m_manager->historial(filtros);

    m_historyTable->clearSpans();
    m_historyTable->setRowCount(filas.isEmpty() ? 1 : filas.size());
    if (filas.isEmpty()) {
        m_historyTable->setItem(0, 0, new QTableWidgetItem(
            QStringLiteral("Sin entrenamientos registrados para los filtros actuales.")));
        m_historyTable->setSpan(0, 0, 1, m_historyTable->columnCount());
        return;
    }

    for (int row = 0; row < filas.size(); ++row) {
        const core::FilaHistorial &fila = filas.at(row);
        m_historyTable->setItem(row, 0,
                                new QTableWidgetItem(fila.fecha.toString(QStringLiteral("dd/MM/yyyy"))));
        m_historyTable->setItem(row, 1, new QTableWidgetItem(fila.rutinaNombre));
        m_historyTable->setItem(row, 2, new QTableWidgetItem(fila.ejercicios));
        m_historyTable->setItem(row, 3, new QTableWidgetItem(QString::number(fila.numeroSeries)));
        m_historyTable->setItem(row, 4, new QTableWidgetItem(fila.repeticiones));
        m_historyTable->setItem(row, 5, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(fila.pesoMaxKg, 0, 'f', 1)));
        m_historyTable->item(row, 0)->setData(Qt::UserRole, fila.entrenamientoId);

        const theme::TableActions actions = theme::makeTableActions(m_historyTable);
        actions.edit->setToolTip(QStringLiteral("Editar entrenamiento"));
        actions.remove->setToolTip(QStringLiteral("Eliminar entrenamiento"));
        const int id = fila.entrenamientoId;
        connect(actions.edit, &QPushButton::clicked, this, [this, id]() { editWorkout(id); });
        connect(actions.remove, &QPushButton::clicked, this, [this, id]() { removeWorkout(id); });
        m_historyTable->setCellWidget(row, 6, actions.widget);
    }
}

void ProgresoWidget::reloadStats()
{
    const core::EstadisticasProgreso stats = m_manager->estadisticas();
    m_totalCard->setValue(QString::number(stats.totalEntrenamientos));
    if (stats.totalEntrenamientos == 0) {
        m_maxCard->setValue(QStringLiteral("—"));
        m_lastCard->setValue(QStringLiteral("Sin registros"));
        return;
    }

    m_maxCard->setValue(QStringLiteral("%1 kg")
                            .arg(stats.pesoMaximoGlobal(), 0, 'f', 1));
    m_lastCard->setValue(QStringLiteral("%1 · %2")
                             .arg(stats.ultimaRutina,
                                  stats.ultimaFecha.toString(QStringLiteral("dd/MM/yyyy"))));
}

void ProgresoWidget::reloadEvolution()
{
    QVector<core::PuntoEvolucion> puntos;
    if (m_exerciseFilter->currentIndex() > 0) {
        puntos = m_manager->evolucion(m_exerciseFilter->currentData().toString());
    } else {
        puntos = m_manager->evolucionTodos();
    }

    m_evolutionTable->clearSpans();
    m_evolutionTable->setRowCount(puntos.isEmpty() ? 1 : puntos.size());
    if (puntos.isEmpty()) {
        m_evolutionTable->setItem(0, 0, new QTableWidgetItem(
            QStringLiteral("Sin datos de evolución todavía.")));
        m_evolutionTable->setSpan(0, 0, 1, m_evolutionTable->columnCount());
        m_chart->setSeries({});
        m_chart->setLabels({});
        m_chart->setCaption(QString());
        return;
    }

    QVector<double> valores;
    QStringList etiquetas;
    valores.reserve(puntos.size());
    for (int row = 0; row < puntos.size(); ++row) {
        const core::PuntoEvolucion &punto = puntos.at(row);
        m_evolutionTable->setItem(row, 0,
                                  new QTableWidgetItem(punto.fecha.toString(QStringLiteral("dd/MM/yyyy"))));
        m_evolutionTable->setItem(row, 1, new QTableWidgetItem(punto.ejercicioNombre));
        m_evolutionTable->setItem(row, 2, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(punto.pesoMaxKg, 0, 'f', 1)));
        valores.append(punto.pesoMaxKg);
        etiquetas.append(punto.fecha.toString(QStringLiteral("dd/MM")));
    }

    m_chart->setLabels(etiquetas);
    m_chart->setSeries({{QStringLiteral("Peso máximo"), theme::color::red(), valores}});
    m_chart->setCaption(QStringLiteral("DATOS REALES"));
}

} // namespace gymtrack
