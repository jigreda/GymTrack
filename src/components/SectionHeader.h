#pragma once

#include <QWidget>
#include <QString>

class QPushButton;

namespace gymtrack {

/* Encabezado de módulo con título, subtítulo, badge DEMO y acción opcional. */
class SectionHeader : public QWidget
{
    Q_OBJECT

public:
    explicit SectionHeader(const QString &title,
                           const QString &subtitle,
                           const QString &actionText = QString(),
                           const QString &actionIcon = QString(),
                           QWidget *parent = nullptr);

    QPushButton *actionButton() const { return m_actionButton; }

private:
    QPushButton *m_actionButton = nullptr;
};

} // namespace gymtrack
