#pragma once

#include <QSize>
#include <QSvgRenderer>
#include <QWidget>

class QLabel;

namespace gymtrack {

/* Banner principal del dashboard, compuesto únicamente con QPainter + SVG local. */
class DashboardBanner : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardBanner(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QSvgRenderer m_hero;
    QSize m_heroDefaultSize;
};

} // namespace gymtrack
