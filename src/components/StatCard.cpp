#include "StatCard.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QVBoxLayout>

namespace gymtrack {

StatCard::StatCard(const QString &title,
                   const QString &value,
                   const QString &iconKey,
                   QWidget *parent,
                   const QString &accent)
    : QFrame(parent)
    , m_valueText(value)
{
    setObjectName(QStringLiteral("statCard"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(138);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);

    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    m_iconBox = new QLabel(this);
    m_iconBox->setObjectName(QStringLiteral("statIcon"));
    m_iconBox->setFixedSize(QSize(44, 44));
    m_iconBox->setAlignment(Qt::AlignCenter);
    m_iconBox->setPixmap(theme::icon(iconKey, QColor(QStringLiteral("#FFFFFF")), 22).pixmap(QSize(22, 22)));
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
