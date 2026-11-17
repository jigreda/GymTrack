#include "DashboardBanner.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QVBoxLayout>

namespace gymtrack {

DashboardBanner::DashboardBanner(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("banner"));
    setFixedHeight(218);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_hero.load(QStringLiteral(":/images/hero-figure.svg"));
    m_heroDefaultSize = m_hero.defaultSize();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 26, 36, 24);
    layout->setSpacing(6);

    auto *kicker = new QLabel(QStringLiteral("ENTRENA CON INTENCIÓN"), this);
    kicker->setObjectName(QStringLiteral("bannerKicker"));

    auto *title = new QLabel(QStringLiteral("GymTrack"), this);
    title->setObjectName(QStringLiteral("bannerTitle"));

    auto *subtitle = new QLabel(
        QStringLiteral("Organiza tus rutinas. Registra tus entrenamientos. Supera tus límites."),
        this);
    subtitle->setObjectName(QStringLiteral("bannerSubtitle"));
    subtitle->setWordWrap(true);
    subtitle->setMaximumWidth(560);

    auto *hint = new QLabel(QStringLiteral("POWERPULSE · INTERFAZ DEMOSTRATIVA"), this);
    hint->setObjectName(QStringLiteral("fieldHint"));

    layout->addWidget(kicker);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addStretch(1);
    layout->addWidget(hint);

    theme::applyShadow(this, 22, 8, QColor(0, 0, 0, 170));
}

void DashboardBanner::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath rounded;
    rounded.addRoundedRect(bounds, 14, 14);
    painter.setClipPath(rounded);

    QLinearGradient background(bounds.topLeft(), bounds.bottomRight());
    background.setColorAt(0.0, QColor(QStringLiteral("#171A24")));
    background.setColorAt(0.55, QColor(QStringLiteral("#11131B")));
    background.setColorAt(1.0, QColor(QStringLiteral("#1A1018")));
    painter.fillPath(rounded, background);

    QRadialGradient glow(QPointF(bounds.right() - 90, bounds.center().y()), 220);
    glow.setColorAt(0.0, QColor(239, 35, 60, 95));
    glow.setColorAt(0.5, QColor(255, 120, 31, 35));
    glow.setColorAt(1.0, QColor(11, 13, 18, 0));
    painter.fillRect(bounds, glow);

    // Franjas diagonales deportivas.
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < 7; ++i) {
        const int offset = i * 58;
        QColor stripeColor = (i % 2 == 0)
                ? QColor(239, 35, 60, 26)
                : QColor(255, 120, 31, 18);
        painter.setBrush(stripeColor);
        painter.drawRect(QRectF(bounds.right() - offset - 18, bounds.top(), 9, bounds.height()));
    }

    // Texto de fondo tipo watermark.
    QFont ghostFont = painter.font();
    ghostFont.setBold(true);
    ghostFont.setPointSize(76);
    painter.setFont(ghostFont);
    painter.setPen(QColor(255, 255, 255, 14));
    painter.drawText(bounds.adjusted(0, -12, -20, 0),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("POWER"));

    // Ilustración deportiva local.
    if (m_hero.isValid() && m_heroDefaultSize.isValid()) {
        const double availableHeight = bounds.height() * 1.02;
        const double ratio = availableHeight / m_heroDefaultSize.height();
        const QSizeF heroSize(m_heroDefaultSize.width() * ratio,
                              m_heroDefaultSize.height() * ratio);
        const QRectF heroRect(bounds.right() - heroSize.width() + 18,
                              bounds.bottom() - heroSize.height() - 2,
                              heroSize.width(),
                              heroSize.height());
        m_hero.render(&painter, heroRect);
    }

    // Línea de acento inferior.
    QLinearGradient accent(bounds.left(), 0, bounds.right(), 0);
    accent.setColorAt(0.0, QColor(QStringLiteral("#EF233C")));
    accent.setColorAt(0.55, QColor(QStringLiteral("#FF3048")));
    accent.setColorAt(1.0, QColor(QStringLiteral("#FF781F")));
    painter.fillRect(QRectF(bounds.left(), bounds.bottom() - 4, bounds.width(), 4), accent);
}

} // namespace gymtrack
