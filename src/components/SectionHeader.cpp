#include "SectionHeader.h"

#include "StyledButton.h"
#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace gymtrack {

SectionHeader::SectionHeader(const QString &title,
                             const QString &subtitle,
                             const QString &actionText,
                             const QString &actionIcon,
                             QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    auto *textColumn = new QVBoxLayout();
    textColumn->setSpacing(3);

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setObjectName(QStringLiteral("sectionTitle"));

    auto *subtitleLabel = new QLabel(subtitle, this);
    subtitleLabel->setObjectName(QStringLiteral("sectionSubtitle"));
    subtitleLabel->setWordWrap(true);

    textColumn->addWidget(titleLabel);
    textColumn->addWidget(subtitleLabel);

    root->addLayout(textColumn, 1);

    if (!actionText.isEmpty()) {
        root->addWidget(theme::demoBadge(this), 0, Qt::AlignVCenter);
        m_actionButton = new StyledButton(actionText,
                                          actionIcon.isEmpty() ? QStringLiteral("plus") : actionIcon,
                                          QStringLiteral("primaryButton"),
                                          this,
                                          16);
        m_actionButton->setMinimumHeight(40);
        root->addWidget(m_actionButton, 0, Qt::AlignVCenter);
    } else {
        root->addWidget(theme::demoBadge(this), 0, Qt::AlignVCenter);
    }
}

} // namespace gymtrack
