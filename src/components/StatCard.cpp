#include "StatCard.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>
#include <QStyle>
#include <QVBoxLayout>

namespace gymtrack {

StatCard::StatCard(const QString &title,
                   const QString &value,
                   const QString &iconKey,
                   QWidget *parent,
                   const QString &accent,
                   const QString &visualPath,
                   const QString &variant)
    : QFrame(parent)
    , m_valueText(value)
{
    setObjectName(QStringLiteral("statCard"));
    m_variant = variant.isEmpty() && !visualPath.isEmpty()
            ? QStringLiteral("photo")
            : variant;

    if (m_variant == QStringLiteral("photo") && !visualPath.isEmpty()) {
        m_visual.load(visualPath);
    }

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(148);

    const bool hasVisual = (m_variant == QStringLiteral("photo") && !m_visual.isNull())
            || m_variant == QStringLiteral("calendar");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, hasVisual ? 96 : 18, 16);
    layout->setSpacing(10);

    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    m_iconBox = new QLabel(this);
    m_iconBox->setObjectName(QStringLiteral("statIcon"));
    m_iconBox->setFixedSize(QSize(44, 44));
    m_iconBox->setAlignment(Qt::AlignCenter);
    m_iconBox->setPixmap(theme::icon(iconKey, QColor(QStringLiteral("#FFFFFF")), 22)
                             .pixmap(QSize(22, 22)));
    setIconAccent(accent);

    auto *badge = theme::demoBadge(this);

    topRow->addWidget(m_iconBox);
    topRow->addStretch(1);
    topRow->addWidget(badge, 0, Qt::AlignTop);

    m_valueLabel = new QLabel(value, this);
    m_valueLabel->setObjectName(QStringLiteral("statValue"));

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setObjectName(QStringLiteral("statTitle"));

    layout->addLayout(topRow);
    layout->addStretch(1);
    layout->addWidget(m_valueLabel);
    layout->addWidget(m_titleLabel);

    theme::applyShadow(this, 16, 5, QColor(0, 0, 0, 120));
}

void StatCard::paintEvent(QPaintEvent *event)
{
    QFrame::paintEvent(event);

    const bool hasPhoto = m_variant == QStringLiteral("photo") && !m_visual.isNull();
    const bool hasCalendar = m_variant == QStringLiteral("calendar");
    if (!hasPhoto && !hasCalendar) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath rounded;
    rounded.addRoundedRect(bounds, 12, 12);
    painter.setClipPath(rounded);

    const QRectF visual(bounds.right() - bounds.width() * 0.34,
                        bounds.top(),
                        bounds.width() * 0.34,
                        bounds.height());

    if (hasPhoto) {
        QPixmap scaled = m_visual.scaled(visual.size().toSize(),
                                        Qt::KeepAspectRatioByExpanding,
                                        Qt::SmoothTransformation);
        painter.drawPixmap(QRectF(visual.left() + (visual.width() - scaled.width()) / 2.0,
                                  visual.top() + (visual.height() - scaled.height()) / 2.0,
                                  scaled.width(),
                                  scaled.height()),
                           scaled,
                           QRectF(scaled.rect()));

        QLinearGradient veil(visual.left(), 0, visual.right(), 0);
        veil.setColorAt(0.0, QColor(20, 20, 20, 245));
        veil.setColorAt(0.45, QColor(20, 20, 20, 180));
        veil.setColorAt(1.0, QColor(20, 20, 20, 80));
        painter.fillRect(visual, veil);
    } else {
        painter.fillRect(visual, QColor(QStringLiteral("#101010")));

        // Pequeño calendario decorativo, sin lógica asociada.
        QPen line(QColor(QStringLiteral("#333333")), 1);
        painter.setPen(line);
        for (int column = 0; column < 3; ++column) {
            const qreal x = visual.left() + 10 + column * 20;
            for (int row = 0; row < 3; ++row) {
                const qreal y = visual.top() + 30 + row * 20;
                painter.drawRect(QRectF(x, y, 14, 13));
            }
        }
        painter.fillRect(QRectF(visual.left() + 8, visual.top() + 12,
                                visual.width() - 16, 10),
                         theme::color::red());
        painter.fillRect(QRectF(visual.left() + 14, visual.top() + 9, 3, 8),
                         QColor(QStringLiteral("#FF7518")));
        painter.fillRect(QRectF(visual.left() + visual.width() - 17,
                                visual.top() + 9, 3, 8),
                         QColor(QStringLiteral("#FF7518")));
    }

    painter.fillRect(QRectF(visual.left(), visual.top() + 18, 2,
                            visual.height() - 36),
                     theme::color::red());
}

void StatCard::setValue(const QString &value)
{
    m_valueText = value;
    if (m_valueLabel) {
        m_valueLabel->setText(value);
    }
}

void StatCard::setIconAccent(const QString &accent)
{
    if (!m_iconBox) {
        return;
    }
    m_iconBox->setProperty("accent", accent);
    m_iconBox->style()->unpolish(m_iconBox);
    m_iconBox->style()->polish(m_iconBox);
}

} // namespace gymtrack
