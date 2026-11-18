#include "RoutineCard.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>
#include <QStyle>
#include <QVBoxLayout>

namespace gymtrack {

RoutineCard::RoutineCard(const QString &title,
                         const QString &subtitle,
                         const QString &iconKey,
                         QWidget *parent,
                         const QString &accent,
                         const QString &imagePath)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("routineCard"));
    if (!imagePath.isEmpty()) {
        m_photo.load(imagePath);
    }

    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(126);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(16, 14, 14, 14);
    root->setSpacing(14);

    m_iconBox = new QLabel(this);
    m_iconBox->setObjectName(QStringLiteral("routineIcon"));
    m_iconBox->setFixedSize(QSize(42, 42));
    m_iconBox->setAlignment(Qt::AlignCenter);
    m_iconBox->setPixmap(theme::icon(iconKey, QColor(QStringLiteral("#FFFFFF")), 21)
                             .pixmap(QSize(21, 21)));
    m_iconBox->setProperty("accent", accent);
    m_iconBox->style()->unpolish(m_iconBox);
    m_iconBox->style()->polish(m_iconBox);

    auto *textColumn = new QVBoxLayout();
    textColumn->setSpacing(4);

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setObjectName(QStringLiteral("routineTitle"));

    auto *subtitleLabel = new QLabel(subtitle, this);
    subtitleLabel->setObjectName(QStringLiteral("routineSubtitle"));
    subtitleLabel->setWordWrap(true);

    textColumn->addWidget(titleLabel);
    textColumn->addWidget(subtitleLabel);

    auto *arrow = new QLabel(this);
    arrow->setPixmap(theme::icon(QStringLiteral("chevron-right"),
                                 QColor(QStringLiteral("#FFFFFF")), 16).pixmap(QSize(16, 16)));
    arrow->setAlignment(Qt::AlignCenter);

    root->addWidget(m_iconBox);
    root->addLayout(textColumn, 1);
    root->addWidget(arrow);

    theme::applyShadow(this, 14, 4, QColor(0, 0, 0, 110));
}

void RoutineCard::paintEvent(QPaintEvent *event)
{
    QFrame::paintEvent(event);

    if (m_photo.isNull()) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath rounded;
    rounded.addRoundedRect(bounds, 12, 12);
    painter.setClipPath(rounded);

    const QRectF photoArea(bounds.left() + bounds.width() * 0.38,
                           bounds.top(),
                           bounds.width() * 0.62,
                           bounds.height());

    QPixmap scaled = m_photo.scaled(photoArea.size().toSize(),
                                    Qt::KeepAspectRatioByExpanding,
                                    Qt::SmoothTransformation);
    painter.drawPixmap(QRectF(photoArea.left() + (photoArea.width() - scaled.width()) / 2.0,
                              photoArea.top() + (photoArea.height() - scaled.height()) / 2.0,
                              scaled.width(),
                              scaled.height()),
                       scaled,
                       QRectF(scaled.rect()));

    QLinearGradient veil(photoArea.left(), 0, photoArea.right(), 0);
    veil.setColorAt(0.00, QColor(20, 20, 20, 250));
    veil.setColorAt(0.35, QColor(20, 20, 20, 215));
    veil.setColorAt(1.00, QColor(20, 20, 20, 115));
    painter.fillRect(photoArea, veil);

    painter.fillRect(QRectF(photoArea.left(), bounds.top(), 2, bounds.height()),
                     theme::color::red());
}

void RoutineCard::setSelected(bool selected)
{
    if (m_selected == selected) {
        return;
    }
    m_selected = selected;
    setProperty("selected", selected);
    style()->unpolish(this);
    style()->polish(this);
    update();
}

void RoutineCard::mousePressEvent(QMouseEvent *event)
{
    if (event && event->button() == Qt::LeftButton) {
        setSelected(true);
        emit clicked();
    }
    QFrame::mousePressEvent(event);
}

} // namespace gymtrack
