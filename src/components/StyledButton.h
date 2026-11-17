#pragma once

#include <QColor>
#include <QPushButton>
#include <QString>

class StyledButton : public QPushButton
{
    Q_OBJECT

public:
    explicit StyledButton(const QString &text,
                          const QString &iconKey,
                          const QString &objectName,
                          QWidget *parent = nullptr,
                          int iconSize = 18,
                          const QColor &tint = QColor(QStringLiteral("#F5F5F7")));

    void setIconKey(const QString &iconKey);
    QString iconKey() const { return m_iconKey; }

private:
    QString m_iconKey;
    QColor m_tint;
    int m_iconSize;
};
