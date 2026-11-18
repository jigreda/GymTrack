#pragma once

#include <QFrame>
#include <QPixmap>
#include <QString>

class QLabel;

namespace gymtrack {

/* Tarjeta de estadística reutilizable en Dashboard y Progreso.
   visualPath/variant son solo decorativos: "photo" o "calendar". */
class StatCard : public QFrame
{
    Q_OBJECT

public:
    explicit StatCard(const QString &title,
                      const QString &value,
                      const QString &iconKey,
                      QWidget *parent = nullptr,
                      const QString &accent = QStringLiteral("red"),
                      const QString &visualPath = QString(),
                      const QString &variant = QString());

    void setValue(const QString &value);
    QString value() const { return m_valueText; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setIconAccent(const QString &accent);

    QLabel *m_iconBox = nullptr;
    QLabel *m_valueLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QPixmap m_visual;
    QString m_valueText;
    QString m_variant;
};

} // namespace gymtrack
