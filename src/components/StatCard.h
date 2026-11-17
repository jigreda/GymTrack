#pragma once

#include <QFrame>
#include <QString>

class QLabel;

namespace gymtrack {

/* Tarjeta de estadística reutilizable en Dashboard y Progreso. */
class StatCard : public QFrame
{
    Q_OBJECT

public:
    explicit StatCard(const QString &title,
                      const QString &value,
                      const QString &iconKey,
                      QWidget *parent = nullptr,
                      const QString &accent = QStringLiteral("red"));

    void setValue(const QString &value);
    QString value() const { return m_valueText; }

private:
    void setIconAccent(const QString &accent);

    QLabel *m_iconBox = nullptr;
    QLabel *m_valueLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QString m_valueText;
};

} // namespace gymtrack
