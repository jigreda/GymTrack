#include "StyledButton.h"

#include "Theme.h"

#include <QSize>

StyledButton::StyledButton(const QString &text,
                           const QString &iconKey,
                           const QString &objectName,
                           QWidget *parent,
                           int iconSize,
                           const QColor &tint)
    : QPushButton(text, parent)
    , m_iconKey(iconKey)
    , m_tint(tint)
    , m_iconSize(iconSize)
{
    setObjectName(objectName);
    setProperty("variant", objectName);
    setCursor(Qt::PointingHandCursor);
    setIconSize(QSize(m_iconSize, m_iconSize));
    setIconKey(m_iconKey);
}

void StyledButton::setIconKey(const QString &iconKey)
{
    m_iconKey = iconKey;
    if (!m_iconKey.isEmpty()) {
        setIcon(gymtrack::theme::icon(m_iconKey, m_tint, m_iconSize));
    }
}
