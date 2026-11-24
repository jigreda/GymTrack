#include "SessionDetailDialog.h"

#include "StyledButton.h"
#include "Theme.h"
#include "core/ProgresoCalculos.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace gymtrack {

namespace {

QString resumenComparacion(const core::ComparacionEjercicio &comparacion)
{
    const QString actual = QStringLiteral("%1 kg × %2")
            .arg(comparacion.pesoActualKg, 0, 'f', 1)
            .arg(comparacion.repeticionesActual);
    const QString nombre = comparacion.ejercicioNombre.isEmpty()
            ? comparacion.ejercicioId
            : comparacion.ejercicioNombre;

    if (!comparacion.tieneSesionAnterior) {
        return QStringLiteral("%1: primera sesión registrada (%2, %3).")
            .arg(nombre, actual, comparacion.fechaActual.toString(QStringLiteral("dd/MM/yyyy")));
    }

    const QString anterior = QStringLiteral("%1 kg × %2")
            .arg(comparacion.pesoAnteriorKg, 0, 'f', 1)
            .arg(comparacion.repeticionesAnterior);
    const QString fechaAnterior = comparacion.fechaAnterior.toString(QStringLiteral("dd/MM/yyyy"));
    const QString fechaActual = comparacion.fechaActual.toString(QStringLiteral("dd/MM/yyyy"));

    if (qFuzzyCompare(comparacion.diferenciaKg, 0.0)) {
        const QString cambioReps = comparacion.repeticionesActual == comparacion.repeticionesAnterior
                ? QStringLiteral("carga y repeticiones estables")
                : QStringLiteral("carga estable, repeticiones de %1 a %2")
                      .arg(comparacion.repeticionesAnterior)
                      .arg(comparacion.repeticionesActual);
        return QStringLiteral("%1: %2 (%3 → %4; %5 → %6).")
            .arg(nombre, cambioReps, anterior, actual, fechaAnterior, fechaActual);
    }

    const QString signo = comparacion.diferenciaKg > 0.0
            ? QStringLiteral("+")
            : QString();
    QString mensaje = QStringLiteral("%1: %2%3 kg respecto a la sesión anterior (%4 → %5; %6 → %7).")
            .arg(nombre)
            .arg(signo)
            .arg(comparacion.diferenciaKg, 0, 'f', 1)
            .arg(anterior, actual, fechaAnterior, fechaActual);

    if (comparacion.diferenciaKg > 0.0
        && comparacion.repeticionesActual < comparacion.repeticionesAnterior) {
        mensaje += QStringLiteral(" Aumentó la carga máxima, pero bajaron las repeticiones: "
                                  "no implica mejora general del rendimiento.");
    }
    return mensaje;
}

} // namespace

SessionDetailDialog::SessionDetailDialog(const core::Entrenamiento &sesion,
                                         const QVector<core::ComparacionEjercicio> &comparaciones,
                                         QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Detalle del entrenamiento"));
    setModal(true);
    resize(QSize(720, 560));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("dialogHeader"));
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 8);
    headerLayout->setSpacing(3);
    auto *titulo = new QLabel(QStringLiteral("Sesión registrada"), header);
    titulo->setObjectName(QStringLiteral("dialogTitle"));
    auto *subtitulo = new QLabel(QStringLiteral("Información histórica de solo lectura · SQLite"),
                                 header);
    subtitulo->setObjectName(QStringLiteral("dialogSubtitle"));
    headerLayout->addWidget(titulo);
    headerLayout->addWidget(subtitulo);
    root->addWidget(header);

    auto *datos = new QHBoxLayout();
    datos->setSpacing(18);
    auto *fechaLabel = new QLabel(
        QStringLiteral("Fecha: %1").arg(sesion.fecha().toString(QStringLiteral("dd/MM/yyyy"))), this);
    auto *rutinaLabel = new QLabel(
        QStringLiteral("Rutina: %1").arg(sesion.rutinaNombre()), this);
    auto *volumenLabel = new QLabel(
        QStringLiteral("Volumen de carga externa: %1 kg")
            .arg(core::calculos::volumenEntrenamiento(sesion), 0, 'f', 1), this);
    for (QLabel *label : {fechaLabel, rutinaLabel, volumenLabel}) {
        label->setObjectName(QStringLiteral("mutedLabel"));
        label->setWordWrap(true);
        datos->addWidget(label);
    }
    root->addLayout(datos);

    auto *seriesTitle = new QLabel(QStringLiteral("Ejercicios y series"), this);
    seriesTitle->setObjectName(QStringLiteral("panelTitle"));
    root->addWidget(seriesTitle);

    auto *tabla = new QTableWidget(this);
    tabla->setObjectName(QStringLiteral("detailTable"));
    theme::configureTable(tabla,
                          {QStringLiteral("Ejercicio"), QStringLiteral("Serie"),
                           QStringLiteral("Repeticiones"), QStringLiteral("Peso"),
                           QStringLiteral("Volumen")},
                          34);
    tabla->setRowCount(sesion.series().size());
    for (int fila = 0; fila < sesion.series().size(); ++fila) {
        const core::SerieRealizada &serie = sesion.series().at(fila);
        tabla->setItem(fila, 0, new QTableWidgetItem(serie.ejercicioNombre()));
        tabla->setItem(fila, 1, new QTableWidgetItem(QString::number(serie.numeroSerie())));
        tabla->setItem(fila, 2, new QTableWidgetItem(QString::number(serie.repeticiones())));
        tabla->setItem(fila, 3, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(serie.pesoKg(), 0, 'f', 1)));
        tabla->setItem(fila, 4, new QTableWidgetItem(
            QStringLiteral("%1 kg").arg(core::calculos::volumenSerie(serie), 0, 'f', 1)));
    }
    root->addWidget(tabla);

    auto *comparacionTitle = new QLabel(QStringLiteral("Comparación con la sesión anterior"), this);
    comparacionTitle->setObjectName(QStringLiteral("panelTitle"));
    root->addWidget(comparacionTitle);

    auto *comparacionLabel = new QLabel(this);
    comparacionLabel->setObjectName(QStringLiteral("mutedLabel"));
    comparacionLabel->setWordWrap(true);
    if (comparaciones.isEmpty()) {
        comparacionLabel->setText(QStringLiteral(
            "No hay sesión anterior con la que comparar estos ejercicios."));
    } else {
        QStringList lineas;
        for (const core::ComparacionEjercicio &comparacion : comparaciones) {
            lineas.append(resumenComparacion(comparacion));
        }
        comparacionLabel->setText(lineas.join(QStringLiteral("\n")));
    }
    root->addWidget(comparacionLabel);

    auto *botones = new QHBoxLayout();
    botones->addStretch(1);
    auto *cerrar = new StyledButton(QStringLiteral("Cerrar"),
                                    QStringLiteral("close"),
                                    QStringLiteral("ghostButton"), this, 16);
    cerrar->setMinimumHeight(38);
    connect(cerrar, &QPushButton::clicked, this, &QDialog::accept);
    botones->addWidget(cerrar);
    root->addLayout(botones);
}

} // namespace gymtrack
