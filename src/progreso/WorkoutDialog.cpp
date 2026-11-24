#include "WorkoutDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/ExerciseCatalog.h"
#include "core/GestorProgreso.h"
#include "core/GymSession.h"
#include "core/TrainingTypes.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

namespace {
int siguienteNumero(const QVector<core::SerieRealizada> &series, const QString &ejercicioId)
{
    int maximo = 0;
    for (const core::SerieRealizada &serie : series) {
        if (serie.ejercicioId() == ejercicioId) {
            maximo = qMax(maximo, serie.numeroSerie());
        }
    }
    return maximo + 1;
}
} // namespace

WorkoutDialog::WorkoutDialog(core::GymSession *session,
                             core::GestorProgreso *manager,
                             QWidget *parent)
    : QDialog(parent)
    , m_session(session)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Registrar entrenamiento"));
    setModal(true);
    resize(QSize(680, 620));
    buildUi();
    updateExerciseCombo();
}

WorkoutDialog::WorkoutDialog(core::GymSession *session,
                             core::GestorProgreso *manager,
                             int entrenamientoId,
                             QWidget *parent)
    : QDialog(parent)
    , m_session(session)
    , m_manager(manager)
    , m_editedId(entrenamientoId)
{
    setObjectName(QStringLiteral("appDialog"));
    setModal(true);
    resize(QSize(680, 620));
    buildUi();
    loadForEdit(entrenamientoId);
    updateExerciseCombo();
}

QString WorkoutDialog::selectedRoutineId() const
{
    return m_routineCombo && m_routineCombo->currentIndex() >= 0
            ? m_routineCombo->currentData().toString()
            : QString();
}

QString WorkoutDialog::selectedExerciseId() const
{
    return m_exerciseCombo && m_exerciseCombo->currentIndex() >= 0
            ? m_exerciseCombo->currentData().toString()
            : QString();
}

void WorkoutDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 8);
    headerLayout->setSpacing(3);
    auto *title = new QLabel(QStringLiteral("Registrar entrenamiento"), header);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("Elige una rutina: solo aparecen sus ejercicios. Guarda las series reales en SQLite."),
        header);
    subtitle->setObjectName(QStringLiteral("dialogSubtitle"));
    subtitle->setWordWrap(true);
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    root->addWidget(header);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(9);

    m_dateEdit = new QDateEdit(this);
    m_dateEdit->setObjectName(QStringLiteral("formDate"));
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDate(QDate::currentDate());
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    m_routineCombo = new QComboBox(this);
    m_routineCombo->setObjectName(QStringLiteral("formCombo"));
    if (m_session) {
        for (const core::Routine &routine : m_session->routines()) {
            m_routineCombo->addItem(routine.name, routine.id);
        }
    }

    m_exerciseCombo = new QComboBox(this);
    m_exerciseCombo->setObjectName(QStringLiteral("formCombo"));

    m_numeroSerieSpin = new QSpinBox(this);
    m_numeroSerieSpin->setObjectName(QStringLiteral("formSpin"));
    m_numeroSerieSpin->setRange(1, 50);
    m_numeroSerieSpin->setValue(1);

    m_repsSpin = new QSpinBox(this);
    m_repsSpin->setObjectName(QStringLiteral("formSpin"));
    m_repsSpin->setRange(1, 200);
    m_repsSpin->setValue(10);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("formSpin"));
    m_weightSpin->setRange(0.0, 1000.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setValue(0.0);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    struct Field {
        const char *label;
        QWidget *widget;
    };
    const Field fields[] = {
        {"Fecha", m_dateEdit},
        {"Rutina", m_routineCombo},
        {"Ejercicio", m_exerciseCombo},
        {"Número de serie", m_numeroSerieSpin},
        {"Repeticiones realizadas", m_repsSpin},
        {"Peso real levantado", m_weightSpin},
    };
    for (const Field &field : fields) {
        auto *label = new QLabel(QString::fromUtf8(field.label), this);
        label->setObjectName(QStringLiteral("formLabel"));
        form->addRow(label, field.widget);
    }
    root->addLayout(form);

    m_hintLabel = new QLabel(this);
    m_hintLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_hintLabel->setWordWrap(true);
    root->addWidget(m_hintLabel);

    auto *seriesTitle = new QLabel(QStringLiteral("Series registradas"), this);
    seriesTitle->setObjectName(QStringLiteral("panelTitle"));
    root->addWidget(seriesTitle);

    m_seriesTable = new QTableWidget(this);
    theme::configureTable(m_seriesTable,
                          {QStringLiteral("Ejercicio"), QStringLiteral("Serie"),
                           QStringLiteral("Repeticiones"), QStringLiteral("Peso real"),
                           QStringLiteral("Quitar")},
                          34);
    m_seriesTable->setObjectName(QStringLiteral("seriesTable"));
    m_seriesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_seriesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_seriesTable->setMinimumHeight(150);
    connect(m_seriesTable, &QTableWidget::cellClicked,
            this, &WorkoutDialog::onSerieCellClicked);
    root->addWidget(m_seriesTable);

    auto *quick = new QHBoxLayout();
    quick->setSpacing(10);
    auto *copiarSerie = new StyledButton(QStringLiteral("Copiar serie anterior"),
                                         QStringLiteral("layers"),
                                         QStringLiteral("ghostButton"), this, 16);
    auto *usarUltima = new StyledButton(QStringLiteral("Usar último entrenamiento como referencia"),
                                        QStringLiteral("calendar"),
                                        QStringLiteral("ghostButton"), this, 16);
    copiarSerie->setMinimumHeight(34);
    usarUltima->setMinimumHeight(34);
    quick->addWidget(copiarSerie);
    quick->addWidget(usarUltima);
    quick->addStretch(1);
    root->addLayout(quick);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    m_addSerieButton = new StyledButton(QStringLiteral("Agregar serie"),
                                        QStringLiteral("plus"),
                                        QStringLiteral("ghostButton"), this, 16);
    auto *cancel = new StyledButton(QStringLiteral("Cancelar"),
                                    QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), this, 16);
    m_saveButton = new StyledButton(QStringLiteral("Guardar entrenamiento"),
                                    QStringLiteral("save"),
                                    QStringLiteral("primaryButton"), this, 16);
    m_addSerieButton->setMinimumHeight(38);
    cancel->setMinimumHeight(38);
    m_saveButton->setMinimumHeight(38);
    buttons->addWidget(m_addSerieButton);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_saveButton);
    root->addLayout(buttons);

    connect(m_routineCombo, &QComboBox::currentIndexChanged,
            this, &WorkoutDialog::updateExerciseCombo);
    connect(m_addSerieButton, &QPushButton::clicked,
            this, &WorkoutDialog::addOrUpdateSerie);
    connect(copiarSerie, &QPushButton::clicked,
            this, &WorkoutDialog::copiarSerieAnterior);
    connect(usarUltima, &QPushButton::clicked,
            this, &WorkoutDialog::usarUltimaSesion);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_saveButton, &QPushButton::clicked, this, &WorkoutDialog::saveWorkout);

    rebuildSeriesTable();
}

void WorkoutDialog::loadForEdit(int id)
{
    if (!m_manager || id <= 0) {
        return;
    }
    const core::Entrenamiento entrenamiento = m_manager->buscarPorId(id);
    if (entrenamiento.id() <= 0) {
        return;
    }

    setWindowTitle(QStringLiteral("Editar entrenamiento"));
    m_dateEdit->setDate(entrenamiento.fecha());
    m_series = entrenamiento.series();
    for (const core::SerieRealizada &serie : m_series) {
        m_historicalExerciseIds.insert(serie.ejercicioId());
    }

    const int routineIndex = m_routineCombo->findData(entrenamiento.rutinaId());
    if (routineIndex >= 0) {
        m_routineCombo->setCurrentIndex(routineIndex);
    } else {
        m_routineCombo->addItem(entrenamiento.rutinaNombre(), entrenamiento.rutinaId());
        m_routineCombo->setCurrentIndex(m_routineCombo->count() - 1);
    }
    if (m_saveButton) {
        m_saveButton->setText(QStringLiteral("Guardar cambios"));
    }
    rebuildSeriesTable();
}

void WorkoutDialog::updateExerciseCombo()
{
    if (!m_exerciseCombo || !m_routineCombo) {
        return;
    }

    const QString current = selectedExerciseId();
    m_exerciseCombo->clear();

    QSet<QString> agregados;
    auto addExercise = [this, &agregados](const QString &id,
                                          const QString &nombre,
                                          const QString &grupo) {
        if (id.isEmpty() || agregados.contains(id)) {
            return;
        }
        agregados.insert(id);
        const QString base = nombre.isEmpty() ? id : nombre;
        m_exerciseCombo->addItem(grupo.isEmpty()
                                     ? base
                                     : QStringLiteral("%1 · %2").arg(base, grupo), id);
    };

    const core::Routine *routine = m_session ? m_session->findRoutine(selectedRoutineId())
                                             : nullptr;
    if (routine) {
        for (const core::RoutineExercise &config : routine->exercises) {
            const core::Exercise *exercise = core::ExerciseCatalog::findById(config.exerciseId);
            const QString grupo = exercise
                    ? core::muscleGroupLabel(exercise->muscleGroup)
                    : QString();
            addExercise(config.exerciseId,
                        exercise ? exercise->name : config.exerciseId,
                        grupo);
        }
    }

    // En edición se conservan ejercicios históricos aunque la rutina haya cambiado.
    for (const core::SerieRealizada &serie : m_series) {
        addExercise(serie.ejercicioId(), serie.ejercicioNombre(), QString());
    }

    const int previous = current.isEmpty() ? -1 : m_exerciseCombo->findData(current);
    m_exerciseCombo->setCurrentIndex(previous >= 0 ? previous : 0);
    m_exerciseCombo->setEnabled(m_exerciseCombo->count() > 0);

    if (m_hintLabel) {
        if (m_exerciseCombo->count() == 0) {
            m_hintLabel->setText(QStringLiteral(
                "Esta rutina no tiene ejercicios seleccionados. No se agregará ninguno automáticamente."));
        } else {
            m_hintLabel->setText(
                QStringLiteral("Solo los %1 ejercicios de la rutina están disponibles. "
                               "El peso es el levantado en cada serie, no el objetivo de la rutina.")
                    .arg(m_exerciseCombo->count()));
        }
    }
    clearSerieInputs();
}

void WorkoutDialog::rebuildSeriesTable()
{
    if (!m_seriesTable) {
        return;
    }
    m_seriesTable->setRowCount(m_series.size());
    for (int row = 0; row < m_series.size(); ++row) {
        const core::SerieRealizada &serie = m_series.at(row);
        m_seriesTable->setItem(row, 0, new QTableWidgetItem(serie.ejercicioNombre()));
        m_seriesTable->setItem(row, 1, new QTableWidgetItem(QString::number(serie.numeroSerie())));
        m_seriesTable->setItem(row, 2,
                               new QTableWidgetItem(QString::number(serie.repeticiones())));
        m_seriesTable->setItem(row, 3,
                               new QTableWidgetItem(QStringLiteral("%1 kg")
                                                        .arg(serie.pesoKg(), 0, 'f', 1)));
        QPushButton *remove = theme::actionButton(QStringLiteral("trash"),
                                                   QStringLiteral("Quitar serie"),
                                                   m_seriesTable);
        connect(remove, &QPushButton::clicked, this, [this, row]() {
            removeSerieInRow(row);
        });
        m_seriesTable->setCellWidget(row, 4, remove);
    }
}

void WorkoutDialog::removeSerieInRow(int row)
{
    if (row < 0 || row >= m_series.size()) {
        return;
    }
    m_series.removeAt(row);
    m_selectedSerieRow = -1;
    if (m_addSerieButton) {
        m_addSerieButton->setText(QStringLiteral("Agregar serie"));
    }
    rebuildSeriesTable();
    clearSerieInputs();
}

void WorkoutDialog::onSerieCellClicked(int row, int column)
{
    if (column == 4 || row < 0 || row >= m_series.size()) {
        return;
    }
    m_selectedSerieRow = row;
    const core::SerieRealizada &serie = m_series.at(row);
    const int exerciseIndex = m_exerciseCombo->findData(serie.ejercicioId());
    if (exerciseIndex >= 0) {
        m_exerciseCombo->setCurrentIndex(exerciseIndex);
    }
    m_numeroSerieSpin->setValue(serie.numeroSerie());
    m_repsSpin->setValue(serie.repeticiones());
    m_weightSpin->setValue(serie.pesoKg());
    if (m_addSerieButton) {
        m_addSerieButton->setText(QStringLiteral("Actualizar serie"));
    }
}

void WorkoutDialog::clearSerieInputs()
{
    m_selectedSerieRow = -1;
    if (m_addSerieButton) {
        m_addSerieButton->setText(QStringLiteral("Agregar serie"));
    }
    if (m_numeroSerieSpin) {
        m_numeroSerieSpin->setValue(siguienteNumero(m_series, selectedExerciseId()));
    }
}

void WorkoutDialog::addOrUpdateSerie()
{
    const QString exerciseId = selectedExerciseId();
    if (exerciseId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("Esta rutina aún no tiene ejercicios. "
                                                "Agregalos desde la pantalla Rutinas."));
        return;
    }

    const QString exerciseName = m_exerciseCombo->currentText();
    core::SerieRealizada serie(m_editedId, exerciseId, exerciseName,
                               m_numeroSerieSpin->value(), m_repsSpin->value(),
                               m_weightSpin->value());

    for (int i = 0; i < m_series.size(); ++i) {
        if (i == m_selectedSerieRow) {
            continue;
        }
        const core::SerieRealizada &otra = m_series.at(i);
        if (otra.ejercicioId() == exerciseId
            && otra.numeroSerie() == serie.numeroSerie()) {
            QMessageBox::warning(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("Ese número de serie ya existe para este ejercicio."));
            return;
        }
    }

    if (m_selectedSerieRow >= 0) {
        serie.setId(m_series.at(m_selectedSerieRow).id());
        m_series[m_selectedSerieRow] = serie;
    } else {
        m_series.append(serie);
    }

    m_repsSpin->setValue(10);
    m_weightSpin->setValue(0.0);
    rebuildSeriesTable();
    clearSerieInputs();
}

void WorkoutDialog::copiarSerieAnterior()
{
    const QString ejercicioId = selectedExerciseId();
    if (ejercicioId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("Selecciona un ejercicio para copiar su serie anterior."));
        return;
    }

    const int numeroActual = m_numeroSerieSpin->value();
    int numeroOrigen = -1;
    int repeticiones = 0;
    double peso = 0.0;
    for (const core::SerieRealizada &serie : m_series) {
        if (serie.ejercicioId() != ejercicioId
            || serie.numeroSerie() >= numeroActual
            || serie.numeroSerie() <= numeroOrigen) {
            continue;
        }
        numeroOrigen = serie.numeroSerie();
        repeticiones = serie.repeticiones();
        peso = serie.pesoKg();
    }

    if (numeroOrigen < 0) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("No hay una serie anterior de este ejercicio para copiar."));
        return;
    }

    m_selectedSerieRow = -1;
    m_numeroSerieSpin->setValue(numeroOrigen + 1);
    m_repsSpin->setValue(repeticiones);
    m_weightSpin->setValue(peso);
    if (m_addSerieButton) {
        m_addSerieButton->setText(QStringLiteral("Agregar serie"));
    }
    // Los valores quedan listos para revisar; no se guarda nada automáticamente.
}

void WorkoutDialog::usarUltimaSesion()
{
    const QString rutinaId = selectedRoutineId();
    if (rutinaId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("Selecciona una rutina existente."));
        return;
    }
    if (!m_manager) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             QStringLiteral("El gestor de progreso no está disponible."));
        return;
    }

    const core::Routine *rutina = m_session ? m_session->findRoutine(rutinaId) : nullptr;
    if (!rutina) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("La rutina seleccionada ya no existe."));
        return;
    }

    QString error;
    const QVector<core::Entrenamiento> sesiones = m_manager->ultimaSesionPorRutina(rutinaId, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"), error);
        return;
    }
    if (sesiones.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("No hay un entrenamiento anterior de esta rutina."));
        return;
    }

    QSet<QString> permitidos;
    for (const core::RoutineExercise &config : rutina->exercises) {
        permitidos.insert(config.exerciseId);
    }

    QVector<core::SerieRealizada> copiadas;
    QSet<QString> pares;
    for (core::SerieRealizada serie : sesiones.first().series()) {
        if (!permitidos.contains(serie.ejercicioId())) {
            continue;
        }
        const QString clave = serie.ejercicioId()
                + QStringLiteral("|") + QString::number(serie.numeroSerie());
        if (pares.contains(clave)) {
            continue;
        }
        pares.insert(clave);
        serie.setId(0);
        serie.setEntrenamientoId(m_editedId);
        copiadas.append(serie);
    }

    if (copiadas.isEmpty()) {
        QMessageBox::information(
            this, QStringLiteral("GymTrack"),
            QStringLiteral("El último entrenamiento no tiene series de los ejercicios "
                           "que hoy pertenecen a esta rutina."));
        return;
    }

    if (!m_series.isEmpty()) {
        const auto respuesta = QMessageBox::question(
            this, QStringLiteral("GymTrack"),
            QStringLiteral("¿Reemplazar las series actuales con los valores de la última sesión?"),
            QMessageBox::Yes | QMessageBox::No);
        if (respuesta != QMessageBox::Yes) {
            return;
        }
    }

    m_series = copiadas;
    rebuildSeriesTable();
    clearSerieInputs();
    QMessageBox::information(
        this, QStringLiteral("GymTrack"),
        QStringLiteral("Valores copiados como referencia. Revísalos y guarda cuando quieras."));
}

void WorkoutDialog::saveWorkout()
{
    if (m_saving) {
        return;
    }
    if (m_series.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             QStringLiteral("No se puede guardar un entrenamiento sin series."));
        return;
    }

    const QString routineId = selectedRoutineId();
    const QString routineName = m_routineCombo->currentText();
    if (routineId.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             QStringLiteral("Selecciona una rutina existente."));
        return;
    }

    QSet<QString> permitidos = m_historicalExerciseIds;
    const core::Routine *routine = m_session ? m_session->findRoutine(routineId) : nullptr;
    if (routine) {
        for (const core::RoutineExercise &config : routine->exercises) {
            permitidos.insert(config.exerciseId);
        }
    }
    for (const core::SerieRealizada &serie : m_series) {
        if (!permitidos.contains(serie.ejercicioId())) {
            QMessageBox::warning(this, QStringLiteral("GymTrack"),
                                 QStringLiteral("Hay series de ejercicios que no pertenecen "
                                                "a la rutina seleccionada."));
            return;
        }
    }

    core::Entrenamiento entrenamiento(m_editedId, routineId, routineName, m_dateEdit->date());
    entrenamiento.setSeries(m_series);
    QString error;
    if (!entrenamiento.isValid(&error)) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"), error);
        return;
    }
    if (!m_manager) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             QStringLiteral("El gestor de progreso no está disponible."));
        return;
    }

    m_saving = true;
    m_saveButton->setEnabled(false);
    const bool guardado = m_editedId > 0
            ? m_manager->actualizar(entrenamiento, &error)
            : m_manager->registrar(entrenamiento, &error);
    m_saving = false;
    if (m_saveButton) {
        m_saveButton->setEnabled(true);
    }

    if (!guardado) {
        QMessageBox::warning(this, QStringLiteral("GymTrack"),
                             error.isEmpty() ? m_manager->lastError() : error);
        return;
    }

    QMessageBox::information(this, QStringLiteral("GymTrack"),
                             QStringLiteral("Entrenamiento guardado correctamente."));
    accept();
}

} // namespace gymtrack
