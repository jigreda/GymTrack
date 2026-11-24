#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QString>

class QFrame;
class QLabel;
class QLineEdit;

namespace gymtrack {
namespace core {
class GestorProgreso;
class GymSession;
}
class SidebarWidget;
class DashboardWidget;
class EjerciciosWidget;
class RutinasWidget;
class ProgresoWidget;
} // namespace gymtrack

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void showScreen(int index);
    void updateTopBar(int index);
    void openTutorial();
    void showFirstRunTutorial();

private:
    void buildUi();

    gymtrack::core::GymSession *m_session = nullptr;
    gymtrack::core::GestorProgreso *m_progressManager = nullptr;
    gymtrack::SidebarWidget *m_sidebar = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_screenTitle = nullptr;
    QLabel *m_screenSubtitle = nullptr;
    QLineEdit *m_searchEdit = nullptr;
};
