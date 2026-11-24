#include "MainWindow.h"

#include "Theme.h"
#include "core/GestorProgreso.h"
#include "core/GymSession.h"
#include "core/TutorialPreferences.h"
#include "components/SidebarWidget.h"
#include "dashboard/DashboardWidget.h"
#include "ejercicios/EjerciciosWidget.h"
#include "progreso/ProgresoWidget.h"
#include "rutinas/RutinasWidget.h"
#include "tutorial/WelcomeTutorialDialog.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSize>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("GymTrack · PowerPulse Dashboard"));

    QPixmap logoPixmap(QStringLiteral(":/images/logo.png"));
    if (!logoPixmap.isNull()) {
        setWindowIcon(QIcon(logoPixmap.scaled(QSize(64, 64),
                                              Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation)));
    } else {
        setWindowIcon(gymtrack::theme::icon(QStringLiteral("dumbbell"),
                                            gymtrack::theme::color::red(), 48));
    }
    setMinimumSize(QSize(1100, 700));
    resize(QSize(1440, 900));
    m_session = new gymtrack::core::GymSession(this);
    m_progressManager = new gymtrack::core::GestorProgreso(
        gymtrack::database::DatabaseManager::defaultDatabasePath(), QString(), this);
    buildUi();
    m_stack->setCurrentIndex(0);
    updateTopBar(0);

    QSettings settings;
    if (!gymtrack::tutorial::isCompleted(settings)) {
        QTimer::singleShot(0, this, &MainWindow::showFirstRunTutorial);
    }
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("mainBackground"));
    setCentralWidget(central);

    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_sidebar = new gymtrack::SidebarWidget(central);
    root->addWidget(m_sidebar);

    auto *rightColumn = new QVBoxLayout();
    rightColumn->setContentsMargins(0, 0, 0, 0);
    rightColumn->setSpacing(0);

    // --- Barra superior ---
    auto *topBar = new QFrame(central);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setFixedHeight(84);

    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(28, 0, 28, 0);
    topLayout->setSpacing(18);

    auto *titleColumn = new QVBoxLayout();
    titleColumn->setSpacing(2);
    m_screenTitle = new QLabel(QStringLiteral("Inicio"), topBar);
    m_screenTitle->setObjectName(QStringLiteral("topbarTitle"));
    m_screenSubtitle = new QLabel(QStringLiteral("Panel general · datos demostrativos"), topBar);
    m_screenSubtitle->setObjectName(QStringLiteral("topbarSubtitle"));
    titleColumn->addWidget(m_screenTitle);
    titleColumn->addWidget(m_screenSubtitle);

    auto *searchBox = new QFrame(topBar);
    searchBox->setObjectName(QStringLiteral("searchBox"));
    searchBox->setFixedWidth(310);
    auto *searchLayout = new QHBoxLayout(searchBox);
    searchLayout->setContentsMargins(0, 0, 0, 0);
    searchLayout->setSpacing(8);

    auto *searchIcon = new QLabel(searchBox);
    searchIcon->setPixmap(gymtrack::theme::icon(QStringLiteral("search"),
                                                gymtrack::theme::color::muted(), 16)
                              .pixmap(QSize(16, 16)));
    m_searchEdit = new QLineEdit(searchBox);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar en GymTrack..."));
    m_searchEdit->setToolTip(QStringLiteral("Búsqueda visual (sin consultas reales)"));
    searchLayout->addWidget(searchIcon);
    searchLayout->addWidget(m_searchEdit);

    auto *notifications = new QPushButton(topBar);
    notifications->setObjectName(QStringLiteral("iconButton"));
    notifications->setIcon(gymtrack::theme::icon(QStringLiteral("bell"),
                                                 gymtrack::theme::color::text(), 18));
    notifications->setIconSize(QSize(18, 18));
    notifications->setFixedSize(QSize(40, 40));
    notifications->setCursor(Qt::PointingHandCursor);
    notifications->setToolTip(QStringLiteral("Notificaciones (demostración)"));
    connect(notifications, &QPushButton::clicked, this, []() {
        gymtrack::theme::showDemoNotice(nullptr,
                                        QStringLiteral("No tienes notificaciones nuevas en esta demo."));
    });

    auto *avatar = new QFrame(topBar);
    avatar->setObjectName(QStringLiteral("avatarButton"));
    avatar->setFixedSize(QSize(36, 36));
    avatar->setToolTip(QStringLiteral("Usuario genérico"));
    auto *avatarLayout = new QHBoxLayout(avatar);
    avatarLayout->setContentsMargins(0, 0, 0, 0);
    auto *avatarIcon = new QLabel(avatar);
    avatarIcon->setPixmap(gymtrack::theme::icon(QStringLiteral("user"),
                                                QColor(QStringLiteral("#FFFFFF")), 18)
                              .pixmap(QSize(18, 18)));
    avatarIcon->setAlignment(Qt::AlignCenter);
    avatarLayout->addWidget(avatarIcon);

    topLayout->addLayout(titleColumn, 1);
    topLayout->addWidget(searchBox);
    topLayout->addWidget(notifications);
    topLayout->addWidget(avatar);

    // --- Stack de pantallas ---
    m_stack = new QStackedWidget(central);
    m_stack->addWidget(new gymtrack::DashboardWidget(m_progressManager, m_stack));
    m_stack->addWidget(new gymtrack::EjerciciosWidget(m_stack));
    m_stack->addWidget(new gymtrack::RutinasWidget(m_session, m_stack));
    m_stack->addWidget(new gymtrack::ProgresoWidget(m_session, m_progressManager, m_stack));

    rightColumn->addWidget(topBar);
    rightColumn->addWidget(m_stack, 1);
    root->addLayout(rightColumn, 1);

    connect(m_sidebar, &gymtrack::SidebarWidget::screenRequested, this, &MainWindow::showScreen);
    connect(m_sidebar, &gymtrack::SidebarWidget::tutorialRequested, this, &MainWindow::openTutorial);
    connect(m_stack, &QStackedWidget::currentChanged, this, &MainWindow::updateTopBar);
    connect(m_stack, &QStackedWidget::currentChanged,
            m_sidebar, &gymtrack::SidebarWidget::setActiveIndex);
}

void MainWindow::showScreen(int index)
{
    if (index >= 0 && index < m_stack->count()) {
        m_stack->setCurrentIndex(index);
    }
}

void MainWindow::showFirstRunTutorial()
{
    QSettings settings;
    if (gymtrack::tutorial::isCompleted(settings)) {
        return;
    }
    gymtrack::WelcomeTutorialDialog dialog(this);
    dialog.exec();
    gymtrack::tutorial::markCompleted(settings, true);
}

void MainWindow::openTutorial()
{
    gymtrack::WelcomeTutorialDialog dialog(this);
    dialog.exec();
}

void MainWindow::updateTopBar(int index)
{
    struct ScreenInfo {
        const char *title;
        const char *subtitle;
    };
    static const ScreenInfo info[] = {
        {"Inicio", "Panel general · datos demostrativos"},
        {"Ejercicios", "Catálogo de ejercicios · datos demostrativos"},
        {"Rutinas", "Organiza tus entrenamientos · datos demostrativos"},
        {"Progreso", "Historial SQLite y evolución real"},
    };

    if (index < 0 || index >= 4) {
        return;
    }
    m_screenTitle->setText(tr(info[index].title));
    m_screenSubtitle->setText(tr(info[index].subtitle));
}
