#include "ProgresoWidget.h"

#include "LineChartWidget.h"
#include "SectionHeader.h"
#include "SessionDetailDialog.h"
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
#include <QFileDialog>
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

    m_filtros.desde = QDate(2000, 1, 1);
    m_filtros.hasta = QDate(2100, 12, 31);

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

    m_volumeLabel = new QLabel(content);
    m_volumeLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_volumeLabel->setWordWrap(true);
    layout->addWidget(m_volumeLabel);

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

    m_statusLabel = new QLabel(content);
    m_statusLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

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

    auto *exportar = new StyledButton(QStringLiteral("Exportar historial"),
                                      QStringLiteral("save"),
                                      QStringLiteral("ghostButton"), historyPanel, 16);
    exportar->setMinimumHeight(32);
    connect(exportar, &QPushButton::clicked, this, &ProgresoWidget::exportarHistorial);
    historyHeader->addWidget(exportar);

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
    m_recordsLabel = new QLabel(evolutionPanel);
    m_recordsLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_recordsLabel->setWordWrap(true);
    evolutionHeader->addWidget(evolutionTitle);
    evolutionHeader->addWidget(m_recordsLabel);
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

void ProgresoWidget::exportarHistorial()
{
    const QString sugerencia = QStringLiteral("gymtrack-historial-%1.csv")
            .arg(QDate::currentDate().toString(Qt::ISODate));
    const QString ruta = QFileDialog::getSaveFileName(
        this, QStringLiteral("Exportar historial"), sugerencia,
        QStringLiteral("Archivos CSV (*.csv)"));
    if (ruta.isEmpty()) {
        return;
    }

    QString error;
    if (!m_manager->exportarHistorialCsv(ruta, m_filtros, &error)) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             error.isEmpty() ? m_manager->lastError() : error);
        return;
    }

    QString alcance;
    if (m_filtros.desde.isValid() && m_filtros.hasta.isValid()) {
        alcance = QStringLiteral("del %1 al %2")
                .arg(m_filtros.desde.toString(QStringLiteral("dd/MM/yyyy")),
                     m_filtros.hasta.toString(QStringLiteral("dd/MM/yyyy")));
    }
    if (!m_filtros.ejercicioId.isEmpty()) {
        const int indice = m_exerciseFilter->findData(m_filtros.ejercicioId);
        const QString nombre = indice >= 0
                ? m_exerciseFilter->itemText(indice)
                : m_filtros.ejercicioId;
        alcance += QStringLiteral(" · ejercicio %1").arg(nombre);
    }
    if (alcance.isEmpty()) {
        alcance = QStringLiteral("todos los registros");
    }

    QMessageBox::information(
        this, QStringLiteral("GymTrack"),
        QStringLiteral("Historial exportado correctamente.\nAlcance: %1").arg(alcance));
}

void ProgresoWidget::showWorkoutDetails(int id)
{
    QString error;
    const core::Entrenamiento sesion = m_manager->buscarPorId(id, &error);
    if (sesion.id() <= 0) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             error.isEmpty()
                                 ? QStringLiteral("No se encontró la sesión solicitada.")
                                 : error);
        return;
    }
    const QVector<core::SerieRealizada> series = m_manager->series(id, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"), error);
        return;
    }
    core::Entrenamiento copia = sesion;
    copia.setSeries(series);

    SessionDetailDialog dialog(copia, m_manager->compararSesionAnterior(id), this);
    dialog.exec();
}

core::FiltrosProgreso ProgresoWidget::filtrosActuales() const
{
    core::FiltrosProgreso filtros;
    filtros.desde = m_fromDate->date();
    filtros.hasta = m_toDate->date();
    filtros.ejercicioId = m_exerciseFilter->currentIndex() > 0
            ? m_exerciseFilter->currentData().toString()
            : QString();
    return filtros;
}

void ProgresoWidget::applyFilters()
{
    const core::FiltrosProgreso nuevos = filtrosActuales();
    QString error;
    if (!nuevos.esValido(&error)) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"), error);
        return;
    }
    if (nuevos == m_filtros) {
        return; // Evita consultas innecesarias.
    }
    m_filtros = nuevos;
    reloadAll();
}

void ProgresoWidget::clearFilters()
{
    m_fromDate->setDate(QDate(2000, 1, 1));
    m_toDate->setDate(QDate(2100, 12, 31));
    m_exerciseFilter->setCurrentIndex(0);
    const core::FiltrosProgreso nuevos = filtrosActuales();
    if (nuevos == m_filtros) {
        return;
    }
    m_filtros = nuevos;
    reloadAll();
}

void ProgresoWidget::actualizarEstadoSqlite()
{
    if (!m_statusLabel) {
        return;
    }
    const QString error = m_manager->lastError();
    if (!m_manager->isReady()) {
        m_statusLabel->setText(QStringLiteral(
            "SQLite no disponible: la base de datos no está abierta. "
            "Los datos no se guardarán hasta corregir el problema."));
    } else if (!error.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("Error SQLite: %1").arg(error));
    } else {
        m_statusLabel->setText(QStringLiteral(
            "SQLite conectado · los filtros se aplican a historial, evolución, "
            "gráfico, récords y tarjetas."));
    }
}

void ProgresoWidget::reloadAll()
{
    reloadStats();
    reloadHistory();
    reloadEvolution();
    actualizarEstadoSqlite();
}

void ProgresoWidget::reloadHistory()
{
    QString error;
    const QVector<core::FilaHistorial> filas = m_manager->historial(m_filtros, &error);

    m_historyTable->clearSpans();
    m_historyTable->setRowCount(filas.isEmpty() ? 1 : filas.size());
    if (filas.isEmpty()) {
        const QString mensaje = error.isEmpty()
                ? QStringLiteral("Sin entrenamientos registrados para los filtros actuales.")
                : QStringLiteral("Error al consultar SQLite: %1").arg(error);
        m_historyTable->setItem(0, 0, new QTableWidgetItem(mensaje));
        m_historyTable->setSpan(0, 0, 1, m_historyTable->columnCount());
        return;
    }

    for (int row = 0; row < filas.size(); ++row) {
        const core::FilaHistorial &fila = filas.at(row);
        m_historyTable->setItem(row, 0,
                                new QTableWidgetItem(fila.fecha.toString(QStringLiteral("dd/MM/yyyy"))));
        m_historyTable->setItem(row, 1, new QTableWidgetItem(fila.rutinaNombre));
        const QString ejercicios = fila.filtradoPorEjercicio
                ? QStringLiteral("%1 (filtrado)").arg(fila.ejercicioFiltradoNombre)
                : fila.ejercicios;
        m_historyTable->setItem(row, 2, new QTableWidgetItem(ejercicios));
        m_historyTable->setItem(row, 3, new QTableWidgetItem(QString::number(fila.numeroSeries)));
        m_historyTable->setItem(row, 4, new QTableWidgetItem(fila.repeticiones));
        m_historyTable->setItem(row, 5, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(fila.pesoMaxKg, 0, 'f', 1)));
        m_historyTable->item(row, 0)->setData(Qt::UserRole, fila.entrenamientoId);

        auto *acciones = new QWidget(m_historyTable);
        auto *accionesLayout = new QHBoxLayout(acciones);
        accionesLayout->setContentsMargins(2, 2, 2, 2);
        accionesLayout->setSpacing(2);
        accionesLayout->setAlignment(Qt::AlignCenter);

        QPushButton *detalles = theme::actionButton(QStringLiteral("chart"),
                                                    QStringLiteral("Ver detalles"), acciones);
        QPushButton *editar = theme::actionButton(QStringLiteral("edit"),
                                                  QStringLiteral("Editar entrenamiento"), acciones);
        QPushButton *eliminar = theme::actionButton(QStringLiteral("trash"),
                                                    QStringLiteral("Eliminar entrenamiento"), acciones);
        accionesLayout->addWidget(detalles);
        accionesLayout->addWidget(editar);
        accionesLayout->addWidget(eliminar);

        const int id = fila.entrenamientoId;
        connect(detalles, &QPushButton::clicked, this, [this, id]() { showWorkoutDetails(id); });
        connect(editar, &QPushButton::clicked, this, [this, id]() { editWorkout(id); });
        connect(eliminar, &QPushButton::clicked, this, [this, id]() { removeWorkout(id); });
        m_historyTable->setCellWidget(row, 6, acciones);
    }
}

void ProgresoWidget::reloadStats()
{
    QString error;
    const core::EstadisticasProgreso stats = m_manager->estadisticas(m_filtros, &error);
    m_volumeLabel->setText(
        QStringLiteral("Volumen de carga externa en las sesiones consultadas: %1 kg. "
                       "Es trabajo externo registrado, no una medida de hipertrofia; "
                       "en ejercicios de peso corporal puede subestimar el trabajo total.")
            .arg(stats.volumenTotalKg, 0, 'f', 1));
    m_totalCard->setValue(QString::number(stats.totalEntrenamientos));
    if (!error.isEmpty()) {
        m_maxCard->setValue(QStringLiteral("Error SQLite"));
        m_lastCard->setValue(QStringLiteral("Sin datos"));
        return;
    }
    if (stats.totalEntrenamientos == 0) {
        m_maxCard->setValue(QStringLiteral("—"));
        m_lastCard->setValue(QStringLiteral("Sin registros"));
        return;
    }

    const double maximo = m_filtros.ejercicioId.isEmpty()
            ? stats.pesoMaximoGlobal()
            : m_manager->pesoMaximo(m_filtros.ejercicioId, m_filtros);
    m_maxCard->setValue(QStringLiteral("%1 kg").arg(maximo, 0, 'f', 1));
    m_lastCard->setValue(QStringLiteral("%1 · %2")
                             .arg(stats.ultimaRutina,
                                  stats.ultimaFecha.toString(QStringLiteral("dd/MM/yyyy"))));
}

void ProgresoWidget::reloadEvolution()
{
    const bool porEjercicio = m_exerciseFilter->currentIndex() > 0;
    const QString ejercicioId = porEjercicio
            ? m_exerciseFilter->currentData().toString()
            : QString();
    m_recordsLabel->setText(porEjercicio
                                ? QStringLiteral("Peso máximo por sesión · orden cronológico")
                                : QStringLiteral("Récords personales y volumen por ejercicio · "
                                                 "selecciona uno para ver su evolución"));
    QString error;

    auto limpiarGrafico = [this](const QString &caption) {
        m_chart->setSeries({});
        m_chart->setLabels({});
        m_chart->setCaption(caption);
    };
    auto filaVacia = [this](const QString &mensaje) {
        m_evolutionTable->clearSpans();
        m_evolutionTable->setRowCount(1);
        m_evolutionTable->setItem(0, 0, new QTableWidgetItem(mensaje));
        m_evolutionTable->setSpan(0, 0, 1, m_evolutionTable->columnCount());
    };

    // "Todos" nunca mezcla pesos de ejercicios distintos: muestra récords.
    if (!porEjercicio) {
        const core::EstadisticasProgreso stats = m_manager->estadisticas(m_filtros, &error);
        limpiarGrafico(error.isEmpty()
                           ? QStringLiteral("SELECCIONA UN EJERCICIO PARA VER SU EVOLUCIÓN")
                           : QStringLiteral("ERROR SQLITE"));
        if (!error.isEmpty()) {
            filaVacia(QStringLiteral("Error al consultar SQLite: %1").arg(error));
            return;
        }
        if (stats.maximos.isEmpty()) {
            filaVacia(QStringLiteral("Sin récords registrados para los filtros actuales."));
            return;
        }

        m_evolutionTable->clearSpans();
        m_evolutionTable->setRowCount(stats.maximos.size());
        for (int row = 0; row < stats.maximos.size(); ++row) {
            const core::RegistroMaximo &record = stats.maximos.at(row);
            m_evolutionTable->setItem(
                row, 0, new QTableWidgetItem(record.fecha.toString(QStringLiteral("dd/MM/yyyy"))));
            m_evolutionTable->setItem(
                row, 1, new QTableWidgetItem(QStringLiteral("%1 · %2 reps · vol. %3 kg")
                                                 .arg(record.ejercicioNombre)
                                                 .arg(record.repeticiones)
                                                 .arg(record.volumenKg, 0, 'f', 1)));
            m_evolutionTable->setItem(
                row, 2, new QTableWidgetItem(
                    QStringLiteral("%1 kg").arg(record.pesoMaxKg, 0, 'f', 1)));
        }
        return;
    }

    const QVector<core::PuntoEvolucion> puntos = m_manager->evolucion(ejercicioId, m_filtros);
    error = m_manager->lastError();
    if (!error.isEmpty()) {
        limpiarGrafico(QStringLiteral("ERROR SQLITE"));
        filaVacia(QStringLiteral("Error al consultar SQLite: %1").arg(error));
        return;
    }
    if (puntos.isEmpty()) {
        limpiarGrafico(QStringLiteral("SIN DATOS DE EVOLUCIÓN"));
        filaVacia(QStringLiteral("Sin datos de evolución para este ejercicio y estos filtros."));
        return;
    }

    QVector<double> valores;
    QStringList etiquetas;
    valores.reserve(puntos.size());
    m_evolutionTable->clearSpans();
    m_evolutionTable->setRowCount(puntos.size());
    for (int row = 0; row < puntos.size(); ++row) {
        const core::PuntoEvolucion &punto = puntos.at(row);
        m_evolutionTable->setItem(
            row, 0, new QTableWidgetItem(punto.fecha.toString(QStringLiteral("dd/MM/yyyy"))));
        m_evolutionTable->setItem(row, 1, new QTableWidgetItem(punto.ejercicioNombre));
        m_evolutionTable->setItem(
            row, 2, new QTableWidgetItem(
                QStringLiteral("%1 kg").arg(punto.pesoMaxKg, 0, 'f', 1)));
        valores.append(punto.pesoMaxKg);
        etiquetas.append(punto.fecha.toString(QStringLiteral("dd/MM")));
    }

    m_chart->setLabels(etiquetas);
    m_chart->setSeries({{puntos.first().ejercicioNombre, theme::color::red(), valores}});
    m_chart->setCaption(QStringLiteral("EVOLUCIÓN · %1")
                            .arg(puntos.first().ejercicioNombre.toUpper()));
}

} // namespace gymtrack
