#include "RoutineCard.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QStyle>
#include <QVBoxLayout>

namespace gymtrack {

RoutineCard::RoutineCard(const QString &title,
                         const QString &subtitle,
                         const QString &iconKey,
                         QWidget *parent,
                         const QString &accent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("routineCard"));
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(112);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(16, 14, 14, 14);
    root->setSpacing(14);

    m_iconBox = new QLabel(this);
    m_iconBox->setObjectName(QStringLiteral("routineIcon"));
    m_iconBox->setFixedSize(QSize(42, 42));
    m_iconBox->setAlignment(Qt::AlignCenter);
    m_iconBox->setPixmap(theme::icon(iconKey, QColor(QStringLiteral("#FFFFFF")), 21).pixmap(QSize(21, 21)));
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
                                 QColor(QStringLiteral("#6B7280")), 16).pixmap(QSize(16, 16)));
    arrow->setAlignment(Qt::AlignCenter);

    root->addWidget(m_iconBox);
    root->addLayout(textColumn, 1);
    root->addWidget(arrow);

    theme::applyShadow(this, 14, 4, QColor(0, 0, 0, 110));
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
