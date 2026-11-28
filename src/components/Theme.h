#pragma once

#include <QColor>
#include <QIcon>
#include <QString>
#include <QStringList>

class QFrame;
class QLabel;
class QPushButton;
class QTableWidget;
class QWidget;

namespace gymtrack {
namespace theme {

/* Paleta centralizada para los elementos dibujados con QPainter. */
namespace color {
QColor background();
QColor sidebar();
QColor card();
QColor panel();
QColor red();
QColor brightRed();
QColor orange();
QColor text();
QColor muted();
QColor border();
} // namespace color

/* Carga la hoja QSS embebida en el resource system. */
QString styleSheet();

/*
 * Devuelve un QIcon generado a partir de los SVG incluidos en resources.qrc.
 * El SVG original es blanco; se teñe con @p tint para mantener consistencia.
 */
QIcon icon(const QString &key, const QColor &tint = color::text(), int size = 20);

/* Sombra suave reutilizable para tarjetas y paneles. */
void applyShadow(QWidget *target,
                 int blurRadius = 18,
                 int verticalOffset = 6,
                 const QColor &color = QColor(0, 0, 0, 150));

/* Aviso visual para acciones demostrativas (sin lógica de negocio). */
void showDemoNotice(QWidget *parent,
                    const QString &message,
                    const QString &title = QStringLiteral("GymTrack · Demo"));

/* Configuración común de tablas oscuras. */
void configureTable(QTableWidget *table,
                    const QStringList &headers,
                    int rowHeight = 44);

/* Botón pequeño para celdas de tabla (editar / eliminar). */
QPushButton *actionButton(const QString &iconKey,
                          const QString &tooltip,
                          QWidget *parent = nullptr);

/* Par de acciones listo para insertar en la última columna de una tabla. */
struct TableActions {
    QWidget *widget = nullptr;
    QPushButton *edit = nullptr;
    QPushButton *remove = nullptr;
};
TableActions makeTableActions(QWidget *parent = nullptr);

/* Acciones de una sesión completa: desplegar detalle, editar y eliminar. */
struct WorkoutTableActions {
    QWidget *widget = nullptr;
    QPushButton *detail = nullptr;
    QPushButton *edit = nullptr;
    QPushButton *remove = nullptr;
};
WorkoutTableActions makeWorkoutActions(QWidget *parent = nullptr);

/* Etiqueta "DEMO" y separador horizontal reutilizables. */
QLabel *demoBadge(QWidget *parent = nullptr);
QFrame *divider(QWidget *parent = nullptr);

} // namespace theme
} // namespace gymtrack
