#include "LineChartWidget.h"

#include "Theme.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>

namespace gymtrack {

LineChartWidget::LineChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(210);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void LineChartWidget::setSeries(const QVector<Series> &series)
{
    m_series = series;
    update();
}

void LineChartWidget::setLabels(const QStringList &labels)
{
    m_labels = labels;
    update();
}

void LineChartWidget::setCaption(const QString &caption)
{
    m_caption = caption;
    update();
}

void LineChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const QRect plot = rect().adjusted(46, 18, -18, -36);
    if (plot.width() < 40 || plot.height() < 40) {
        return;
    }

    // Fondo del área de graficado.
    painter.fillRect(plot, QColor(8, 8, 8, 170));

    // Rango de valores con un pequeño margen.
    double minValue = 0.0;
    double maxValue = 100.0;
    bool first = true;
    for (const Series &series : m_series) {
        for (double value : series.values) {
            if (first) {
                minValue = maxValue = value;
                first = false;
            }
            minValue = qMin(minValue, value);
            maxValue = qMax(maxValue, value);
        }
    }
    if (first) {
        painter.setPen(QColor(QStringLiteral("#AAAAAA")));
        painter.drawText(plot, Qt::AlignCenter, QStringLiteral("Sin datos. Registra tu primer entrenamiento."));
        return;
    }
    if (qFuzzyCompare(minValue, maxValue)) {
        minValue -= 5.0;
        maxValue += 5.0;
    }
    const double padding = qMax(4.0, (maxValue - minValue) * 0.12);
    minValue -= padding;
    maxValue += padding;

    auto yForValue = [&](double value) -> double {
        const double ratio = (value - minValue) / (maxValue - minValue);
        return plot.bottom() - ratio * plot.height();
    };

    // Cuadrícula horizontal y etiquetas de eje.
    QFont axisFont = painter.font();
    axisFont.setPointSize(8);
    painter.setFont(axisFont);
    QFontMetrics metrics(axisFont);

    const int horizontalLines = 5;
    for (int i = 0; i <= horizontalLines; ++i) {
        const double ratio = static_cast<double>(i) / horizontalLines;
        const int y = qRound(plot.bottom() - ratio * plot.height());
        QPen gridPen(QColor(QStringLiteral("#242424")), 1, Qt::SolidLine);
        painter.setPen(gridPen);
        painter.drawLine(plot.left(), y, plot.right(), y);

        const int labelValue = qRound(minValue + ratio * (maxValue - minValue));
        painter.setPen(QColor(QStringLiteral("#7A7A7A")));
        painter.drawText(plot.left() - 10 - metrics.horizontalAdvance(QString::number(labelValue)),
                         y + metrics.height() / 2 - 2,
                         QString::number(labelValue));
    }

    // Cuadrícula vertical y etiquetas de periodo.
    const int count = m_labels.isEmpty() ? 6 : m_labels.size();
    for (int i = 0; i < count; ++i) {
        const double ratio = count <= 1 ? 0.0 : static_cast<double>(i) / (count - 1);
        const int x = qRound(plot.left() + ratio * plot.width());
        painter.setPen(QPen(QColor(QStringLiteral("#1A1A1A")), 1, Qt::SolidLine));
        painter.drawLine(x, plot.top(), x, plot.bottom());

        if (i < m_labels.size()) {
            painter.setPen(QColor(QStringLiteral("#7A7A7A")));
            const int textWidth = metrics.horizontalAdvance(m_labels.at(i));
            painter.drawText(qMax(plot.left(), x - textWidth / 2),
                             plot.bottom() + 20,
                             m_labels.at(i));
        }
    }

    // Series.
    for (const Series &series : m_series) {
        if (series.values.isEmpty()) {
            continue;
        }

        QVector<QPointF> points;
        points.reserve(series.values.size());
        for (int i = 0; i < series.values.size(); ++i) {
            const double ratio = series.values.size() <= 1
                    ? 0.0
                    : static_cast<double>(i) / (series.values.size() - 1);
            points.append(QPointF(plot.left() + ratio * plot.width(),
                                  yForValue(series.values.at(i))));
        }

        // Área con degradado.
        QPainterPath area;
        area.moveTo(points.first().x(), plot.bottom());
        for (const QPointF &point : points) {
            area.lineTo(point);
        }
        area.lineTo(points.last().x(), plot.bottom());
        area.closeSubpath();

        QLinearGradient fillGradient(0, plot.top(), 0, plot.bottom());
        QColor fillColor = series.color;
        fillColor.setAlpha(90);
        fillGradient.setColorAt(0.0, fillColor);
        QColor transparentColor = series.color;
        transparentColor.setAlpha(0);
        fillGradient.setColorAt(1.0, transparentColor);
        painter.fillPath(area, fillGradient);

        // Línea principal.
        QPainterPath line;
        line.moveTo(points.first());
        for (int i = 1; i < points.size(); ++i) {
            line.lineTo(points.at(i));
        }
        QPen linePen(series.color, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(linePen);
        painter.drawPath(line);

        // Puntos resaltados.
        for (const QPointF &point : points) {
            painter.setPen(Qt::NoPen);
            QColor glow = series.color;
            glow.setAlpha(60);
            painter.setBrush(glow);
            painter.drawEllipse(point, 8.0, 8.0);

            painter.setBrush(series.color);
            painter.drawEllipse(point, 4.5, 4.5);

            painter.setPen(QPen(QColor(QStringLiteral("#FFFFFF")), 1.2));
            painter.setBrush(QColor(QStringLiteral("#141414")));
            painter.drawEllipse(point, 2.0, 2.0);
        }
    }

    // Métrica y unidad del gráfico.
    if (!m_caption.isEmpty()) {
        QFont captionFont = painter.font();
        captionFont.setPointSize(8);
        captionFont.setBold(true);
        painter.setFont(captionFont);
        painter.setPen(QColor(QStringLiteral("#7A7A7A")));
        painter.drawText(rect().adjusted(0, 4, -18, 0), Qt::AlignRight | Qt::AlignTop, m_caption);
    }
}

} // namespace gymtrack
