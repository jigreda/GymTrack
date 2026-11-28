#pragma once

#include <QColor>
#include <QStringList>
#include <QVector>
#include <QWidget>

namespace gymtrack {

/* Gráfico de series calculadas por el servicio de estadísticas. */
class LineChartWidget : public QWidget
{
    Q_OBJECT

public:
    struct Series {
        QString name;
        QColor color;
        QVector<double> values;
    };

    explicit LineChartWidget(QWidget *parent = nullptr);

    void setSeries(const QVector<Series> &series);
    void setLabels(const QStringList &labels);
    void setCaption(const QString &caption);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<Series> m_series;
    QStringList m_labels;
    QString m_caption;
};

} // namespace gymtrack
