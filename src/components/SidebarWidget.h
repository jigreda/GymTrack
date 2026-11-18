#pragma once

#include <QFrame>
#include <QList>

class QButtonGroup;
class StyledButton;

namespace gymtrack {

/*
 * Barra lateral de navegación.
 * Emite el índice de pantalla solicitado (0..3); MainWindow decide qué
 * widget mostrar en el QStackedWidget.
 */
class SidebarWidget : public QFrame
{
    Q_OBJECT

public:
    enum ScreenIndex {
        Dashboard = 0,
        Ejercicios = 1,
        Rutinas = 2,
        Progreso = 3
    };
    Q_ENUM(ScreenIndex)

    explicit SidebarWidget(QWidget *parent = nullptr);

public slots:
    void setActiveIndex(int index);

signals:
    void screenRequested(int index);
    void tutorialRequested();

private:
    void buildUi();

    QButtonGroup *m_navigationGroup = nullptr;
    QList<StyledButton *> m_buttons;
};

} // namespace gymtrack
