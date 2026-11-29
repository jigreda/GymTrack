#include "MainWindow.h"

#include "Theme.h"
#include "core/GymSession.h"
#include "core/TutorialPreferences.h"
#include "persistence/Database.h"
#include "components/SidebarWidget.h"
#include "dashboard/DashboardWidget.h"
#include "ejercicios/EjerciciosWidget.h"
#include "progreso/ProgresoWidget.h"
#include "rutinas/RutinasWidget.h"
#include "tutorial/WelcomeTutorialDialog.h"

#include <QDate>
#include <QDialog>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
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
    m_session = new gymtrack::core::GymSession(gymtrack::persistence::Database::defaultPath(), this);
    buildUi();
    syncUserProfile(m_session->userName());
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
    m_screenSubtitle = new QLabel(QStringLiteral("Panel general · perfil local"), topBar);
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
    m_searchEdit->setPlaceholderText(QStringLiteral("Buscar ejercicios o rutinas... (Enter)"));
    m_searchEdit->setToolTip(QStringLiteral("Busca en tus rutinas o en el catálogo de ejercicios y pulsa Enter"));
    searchLayout->addWidget(searchIcon);
    searchLayout->addWidget(m_searchEdit);

    m_profileButton = new QPushButton(topBar);
    m_profileButton->setObjectName(QStringLiteral("ghostButton"));
    m_profileButton->setIcon(gymtrack::theme::icon(QStringLiteral("user"),
                                                   gymtrack::theme::color::text(), 16));
    m_profileButton->setIconSize(QSize(16, 16));
    m_profileButton->setMinimumHeight(38);
    m_profileButton->setCursor(Qt::PointingHandCursor);
    m_profileButton->setToolTip(QStringLiteral("Editar nombre del perfil local"));
    connect(m_profileButton, &QPushButton::clicked, this, &MainWindow::editLocalProfile);

    topLayout->addLayout(titleColumn, 1);
    topLayout->addWidget(searchBox);
    topLayout->addWidget(m_profileButton);

    // --- Stack de pantallas ---
    m_stack = new QStackedWidget(central);
    auto *dashboard = new gymtrack::DashboardWidget(m_session, m_stack);
    connect(dashboard, &gymtrack::DashboardWidget::screenRequested, this, &MainWindow::showScreen);
    m_ejercicios = new gymtrack::EjerciciosWidget(m_session, m_stack);
    m_rutinas = new gymtrack::RutinasWidget(m_session, m_stack);
    m_stack->addWidget(dashboard);
    m_stack->addWidget(m_ejercicios);
    m_stack->addWidget(m_rutinas);
    m_stack->addWidget(new gymtrack::ProgresoWidget(m_session, m_stack));

    rightColumn->addWidget(topBar);
    rightColumn->addWidget(m_stack, 1);
    root->addLayout(rightColumn, 1);

    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::performGlobalSearch);
    connect(m_session, &gymtrack::core::GymSession::userProfileChanged,
            this, &MainWindow::syncUserProfile);
    connect(m_sidebar, &gymtrack::SidebarWidget::screenRequested, this, &MainWindow::showScreen);
    connect(m_sidebar, &gymtrack::SidebarWidget::tutorialRequested, this, &MainWindow::openTutorial);
    connect(m_sidebar, &gymtrack::SidebarWidget::backupRequested, this, &MainWindow::backupDatabase);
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
        {"Inicio", "Panel general · perfil local"},
        {"Ejercicios", "Catálogo de ejercicios · SQLite"},
        {"Rutinas", "Organiza tus entrenamientos · SQLite"},
        {"Progreso", "Historial y evolución · SQLite"},
    };

    if (index < 0 || index >= 4) {
        return;
    }
    m_screenTitle->setText(tr(info[index].title));
    if (index == 0 && m_session && !m_session->userName().isEmpty()) {
        m_screenSubtitle->setText(QStringLiteral("Panel general · %1").arg(m_session->userName()));
    } else {
        m_screenSubtitle->setText(tr(info[index].subtitle));
    }
}

void MainWindow::performGlobalSearch()
{
    if (!m_searchEdit || !m_session) {
        return;
    }
    const QString query = m_searchEdit->text().trimmed();
    if (query.isEmpty()) {
        return;
    }

    auto hasRoutineMatch = [&]() {
        for (const auto &routine : m_session->routines()) {
            if (routine.name.contains(query, Qt::CaseInsensitive)) {
                return true;
            }
        }
        return false;
    };

    const bool onRoutines = m_stack && m_stack->currentIndex() == gymtrack::SidebarWidget::Rutinas;
    const bool routineMatch = hasRoutineMatch();
    const bool exerciseMatch = !m_session->filterExercises(gymtrack::core::TrainingCategory::All, query).isEmpty();

    if ((onRoutines && routineMatch) || (!exerciseMatch && routineMatch)) {
        showScreen(gymtrack::SidebarWidget::Rutinas);
        if (m_rutinas) {
            m_rutinas->applyExternalSearch(query);
        }
    } else {
        showScreen(gymtrack::SidebarWidget::Ejercicios);
        if (m_ejercicios) {
            m_ejercicios->applyExternalSearch(query);
        }
    }
}

void MainWindow::editLocalProfile()
{
    if (!m_session) {
        return;
    }
    bool ok = false;
    const QString updated = QInputDialog::getText(
        this,
        QStringLiteral("Perfil local"),
        QStringLiteral("Nombre del perfil local:"),
        QLineEdit::Normal,
        m_session->userName(),
        &ok);
    if (!ok) {
        return;
    }
    if (!m_session->updateUserName(updated)) {
        QMessageBox::warning(this, QStringLiteral("No se pudo actualizar"), m_session->lastError());
    }
}

void MainWindow::backupDatabase()
{
    if (!m_session) {
        return;
    }
    const QString suggestedName = QStringLiteral("gymtrack_respaldo_%1.sqlite")
            .arg(QDate::currentDate().toString(Qt::ISODate));
    const QString destination = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Guardar respaldo de GymTrack"),
        suggestedName,
        QStringLiteral("Base SQLite (*.sqlite);;Todos los archivos (*)"));
    if (destination.isEmpty()) {
        return;
    }
    if (!m_session->backupDatabase(destination)) {
        QMessageBox::warning(this, QStringLiteral("Error al respaldar"), m_session->lastError());
        return;
    }
    QMessageBox::information(
        this,
        QStringLiteral("Respaldo completado"),
        QStringLiteral("Se guardó una copia segura de tu base de datos en:\n%1").arg(destination));
}

void MainWindow::syncUserProfile(const QString &userName)
{
    if (m_profileButton) {
        m_profileButton->setText(userName);
    }
    if (m_sidebar) {
        m_sidebar->setProfileName(userName);
    }
    if (m_stack && m_stack->currentIndex() == 0 && m_screenSubtitle) {
        m_screenSubtitle->setText(QStringLiteral("Panel general · %1").arg(userName));
    }
}
