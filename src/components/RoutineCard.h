#pragma once

#include <QFrame>
#include <QString>

class QLabel;

namespace gymtrack {

/* Tarjeta de rutina seleccionable (Dashboard y módulo de Rutinas). */
class RoutineCard : public QFrame
{
    Q_OBJECT
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected)

public:
    explicit RoutineCard(const QString &title,
                         const QString &subtitle,
                         const QString &iconKey,
                         QWidget *parent = nullptr,
                         const QString &accent = QStringLiteral("red"));

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QLabel *m_iconBox = nullptr;
    bool m_selected = false;
};

} // namespace gymtrack
