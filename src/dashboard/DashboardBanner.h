#pragma once

#include <QPixmap>
#include <QWidget>

namespace gymtrack {

/* Banner principal: fotografía deportiva local + superposición oscura. */
class DashboardBanner : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardBanner(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_photo;
};

} // namespace gymtrack
