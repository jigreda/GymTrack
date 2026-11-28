#include "DashboardBanner.h"

#include "Theme.h"

#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

namespace gymtrack {

DashboardBanner::DashboardBanner(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("banner"));
    setFixedHeight(224);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_photo.load(QStringLiteral(":/images/hero-gym.jpg"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 28, 36, 22);
    layout->setSpacing(4);

    auto *kicker = new QLabel(QStringLiteral("POWERPULSE DASHBOARD"), this);
    kicker->setObjectName(QStringLiteral("bannerKicker"));

    auto *title = new QLabel(QStringLiteral("Bienvenido a GymTrack"), this);
    title->setObjectName(QStringLiteral("bannerTitle"));

    auto *subtitle = new QLabel(
        QStringLiteral("Organiza tus rutinas, registra tus entrenamientos y sigue tu progreso en el gimnasio."),
        this);
    subtitle->setObjectName(QStringLiteral("bannerSubtitle"));
    subtitle->setWordWrap(true);
    subtitle->setMaximumWidth(590);

    auto *hint = new QLabel(QStringLiteral("PERFIL LOCAL · HISTORIAL GUARDADO EN TU EQUIPO"), this);
    hint->setObjectName(QStringLiteral("fieldHint"));
    hint->setMaximumWidth(560);

    for (QLabel *label : {title, subtitle}) {
        auto *shadow = new QGraphicsDropShadowEffect(label);
        shadow->setBlurRadius(12);
        shadow->setOffset(0, 1);
        shadow->setColor(QColor(0, 0, 0, 210));
        label->setGraphicsEffect(shadow);
    }

    layout->addWidget(kicker);
    layout->addWidget(title);
    layout->addSpacing(4);
    layout->addWidget(subtitle);
    layout->addStretch(1);
    layout->addWidget(hint);

    theme::applyShadow(this, 20, 7, QColor(0, 0, 0, 150));
}

void DashboardBanner::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath rounded;
    rounded.addRoundedRect(bounds, 14, 14);
    painter.setClipPath(rounded);

    painter.fillPath(rounded, QColor(QStringLiteral("#080808")));

    // Fotografía deportiva real en el lado derecho, recortada sin distorsión.
    if (!m_photo.isNull()) {
        const QRectF photoArea(bounds.left() + bounds.width() * 0.40,
                               bounds.top(),
                               bounds.width() * 0.60,
                               bounds.height());
        QPixmap scaled = m_photo.scaled(photoArea.size().toSize(),
                                       Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation);
        const QRectF target(photoArea.left() + (photoArea.width() - scaled.width()) / 2.0,
                            photoArea.top() + (photoArea.height() - scaled.height()) / 2.0,
                            scaled.width(),
                            scaled.height());
        painter.drawPixmap(target, scaled, QRectF(scaled.rect()));
    }

    // Superposición oscura: texto legible a la izquierda, foto visible a la derecha.
    QLinearGradient overlay(bounds.left(), 0, bounds.right(), 0);
    overlay.setColorAt(0.00, QColor(8, 8, 8, 255));
    overlay.setColorAt(0.38, QColor(8, 8, 8, 240));
    overlay.setColorAt(0.68, QColor(8, 8, 8, 175));
    overlay.setColorAt(1.00, QColor(8, 8, 8, 105));
    painter.fillPath(rounded, overlay);

    QLinearGradient bottomGlow(bounds.left(), bounds.bottom(), bounds.left(), bounds.bottom() - 46);
    bottomGlow.setColorAt(0.0, QColor(231, 25, 50, 70));
    bottomGlow.setColorAt(1.0, QColor(231, 25, 50, 0));
    painter.fillRect(QRectF(bounds.left(), bounds.bottom() - 46, bounds.width(), 46), bottomGlow);

    // Acento rojo discreto junto al bloque de texto.
    painter.fillRect(QRectF(bounds.left() + 22, bounds.top() + 28, 3, 62),
                     theme::color::red());

    // Línea inferior de acento.
    QLinearGradient accent(bounds.left(), 0, bounds.right(), 0);
    accent.setColorAt(0.0, QColor(QStringLiteral("#E71932")));
    accent.setColorAt(0.7, QColor(QStringLiteral("#FF243D")));
    accent.setColorAt(1.0, QColor(QStringLiteral("#FF7518")));
    painter.fillRect(QRectF(bounds.left(), bounds.bottom() - 3, bounds.width(), 3), accent);
}

} // namespace gymtrack
