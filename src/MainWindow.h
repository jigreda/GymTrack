#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QString>

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;

namespace gymtrack {
namespace core {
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
    void performGlobalSearch();
    void editLocalProfile();
    void backupDatabase();
    void syncUserProfile(const QString &userName);
    void openTutorial();
    void showFirstRunTutorial();

private:
    void buildUi();

    gymtrack::core::GymSession *m_session = nullptr;
    gymtrack::SidebarWidget *m_sidebar = nullptr;
    gymtrack::EjerciciosWidget *m_ejercicios = nullptr;
    gymtrack::RutinasWidget *m_rutinas = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_screenTitle = nullptr;
    QLabel *m_screenSubtitle = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_profileButton = nullptr;
};
