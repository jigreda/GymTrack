#include "WelcomeTutorialDialog.h"

#include "StyledButton.h"
#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSize>
#include <QStackedWidget>
#include <QStringList>
#include <QTransform>
#include <QVBoxLayout>
#include <QWidget>

namespace gymtrack {
namespace {

QLabel *bodyLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("tutorialBody"));
    label->setWordWrap(true);
    return label;
}

QLabel *sectionLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("tutorialTipTitle"));
    label->setWordWrap(true);
    return label;
}

QLabel *leadLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("tutorialLead"));
    label->setWordWrap(true);
    return label;
}

QVBoxLayout *startPage(QWidget *page, int step, const QString &title)
{
    page->setObjectName(QStringLiteral("tutorialPage"));
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 2, 4, 4);
    layout->setSpacing(10);

    auto *eyebrow = new QLabel(QStringLiteral("PASO %1 DE 5").arg(step), page);
    eyebrow->setObjectName(QStringLiteral("tutorialEyebrow"));

    auto *titleLabel = new QLabel(title, page);
    titleLabel->setObjectName(QStringLiteral("tutorialTitle"));
    titleLabel->setWordWrap(true);

    layout->addWidget(eyebrow);
    layout->addWidget(titleLabel);
    layout->addSpacing(6);
    return layout;
}

QFrame *tipCard(const QString &iconKey,
                const QString &title,
                const QString &text,
                QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("tutorialCard"));
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(12);

    auto *icon = new QLabel(card);
    icon->setPixmap(theme::icon(iconKey, theme::color::red(), 22)
                        .pixmap(QSize(22, 22)));
    icon->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    auto *textColumn = new QVBoxLayout();
    textColumn->setSpacing(3);
    textColumn->addWidget(sectionLabel(title, card));
    textColumn->addWidget(bodyLabel(text, card));
    layout->addWidget(icon, 0, Qt::AlignTop);
    layout->addLayout(textColumn, 1);
    return card;
}

} // namespace

WelcomeTutorialDialog::WelcomeTutorialDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("appDialog"));
    setWindowTitle(QStringLiteral("Bienvenido a GymTrack"));
    setModal(true);
    resize(QSize(800, 620));
    setMinimumSize(QSize(680, 520));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 18);
    root->setSpacing(14);
    root->addWidget(buildContent());

    m_pages->setCurrentIndex(0);
    updateControls();
}

QWidget *WelcomeTutorialDialog::buildContent()
{
    auto *container = new QWidget(this);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *brandRow = new QHBoxLayout();
    auto *brandIcon = new QLabel(container);
    brandIcon->setPixmap(theme::icon(QStringLiteral("dumbbell"),
                                     theme::color::red(), 24)
                             .pixmap(QSize(24, 24)));
    auto *brandText = new QLabel(QStringLiteral("GYMTRACK · GUÍA RÁPIDA"), container);
    brandText->setObjectName(QStringLiteral("tutorialEyebrow"));
    brandRow->addWidget(brandIcon);
    brandRow->addWidget(brandText);
    brandRow->addStretch(1);
    layout->addLayout(brandRow);

    m_progress = new QProgressBar(container);
    m_progress->setObjectName(QStringLiteral("tutorialProgress"));
    m_progress->setRange(1, 5);
    m_progress->setValue(1);
    m_progress->setFormat(QStringLiteral("%v / %m"));
    m_progress->setTextVisible(true);
    m_progress->setFixedHeight(18);
    layout->addWidget(m_progress);

    m_pages = new QStackedWidget(container);
    m_pages->addWidget(buildPage1());
    m_pages->addWidget(buildPage2());
    m_pages->addWidget(buildPage3());
    m_pages->addWidget(buildPage4());
    m_pages->addWidget(buildPage5());

    auto *scroll = new QScrollArea(container);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(m_pages);
    layout->addWidget(scroll, 1);

    m_stepLabel = new QLabel(QStringLiteral("Paso 1 de 5"), container);
    m_stepLabel->setObjectName(QStringLiteral("mutedLabel"));
    layout->addWidget(m_stepLabel);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    m_previousButton = new StyledButton(QStringLiteral("Anterior"), QStringLiteral("chevron-right"),
                                        QStringLiteral("ghostButton"), container, 16);
    m_nextButton = new StyledButton(QStringLiteral("Siguiente"), QStringLiteral("chevron-right"),
                                    QStringLiteral("primaryButton"), container, 16);
    m_skipButton = new StyledButton(QStringLiteral("Omitir"), QString(),
                                    QStringLiteral("linkButton"), container, 16);
    m_finishButton = new StyledButton(QStringLiteral("Comenzar"), QStringLiteral("check"),
                                      QStringLiteral("primaryButton"), container, 16);

    for (QPushButton *button : {m_previousButton, m_nextButton, m_skipButton, m_finishButton}) {
        button->setMinimumHeight(38);
    }
    m_previousButton->setToolTip(QStringLiteral("Volver al paso anterior"));
    m_nextButton->setToolTip(QStringLiteral("Continuar al siguiente paso"));
    m_skipButton->setToolTip(QStringLiteral("Cerrar la guía y usar la aplicación"));
    m_finishButton->setToolTip(QStringLiteral("Cerrar la guía y comenzar"));
    m_previousButton->setIcon(theme::icon(QStringLiteral("chevron-right"),
                                          theme::color::text(), 16));
    // Flecha invertida para el botón Anterior.
    QPixmap previousPixmap = m_previousButton->icon().pixmap(QSize(16, 16));
    if (!previousPixmap.isNull()) {
        m_previousButton->setIcon(QIcon(previousPixmap.transformed(QTransform().scale(-1, 1))));
    }

    buttons->addWidget(m_previousButton);
    buttons->addWidget(m_nextButton);
    buttons->addWidget(m_finishButton);
    buttons->addStretch(1);
    buttons->addWidget(m_skipButton);
    layout->addLayout(buttons);

    connect(m_pages, &QStackedWidget::currentChanged, this, &WelcomeTutorialDialog::updateControls);
    connect(m_previousButton, &QPushButton::clicked, this, &WelcomeTutorialDialog::goPrevious);
    connect(m_nextButton, &QPushButton::clicked, this, &WelcomeTutorialDialog::goNext);
    connect(m_finishButton, &QPushButton::clicked, this, &WelcomeTutorialDialog::finish);
    connect(m_skipButton, &QPushButton::clicked, this, &WelcomeTutorialDialog::skip);

    return container;
}

QWidget *WelcomeTutorialDialog::buildPage1()
{
    auto *page = new QWidget();
    auto *layout = startPage(page, 1, QStringLiteral("Bienvenido a GymTrack"));
    layout->addWidget(leadLabel(
        QStringLiteral("En cinco pasos conocerás las acciones principales."), page));

    auto *photo = new QLabel(page);
    photo->setObjectName(QStringLiteral("tutorialPhoto"));
    QPixmap source(QStringLiteral(":/images/hero-gym.jpg"));
    if (!source.isNull()) {
        photo->setPixmap(source.scaled(QSize(720, 190), Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation));
    }
    photo->setFixedHeight(150);
    photo->setScaledContents(true);
    layout->addWidget(photo);

    layout->addWidget(bodyLabel(
        QStringLiteral("GymTrack te ayuda a organizar tus rutinas, seleccionar ejercicios "
                       "y registrar tus entrenamientos."), page));
    layout->addWidget(bodyLabel(
        QStringLiteral("Puedes adaptar tus rutinas a tu nivel y tus objetivos."), page));
    layout->addStretch(1);
    return page;
}

QWidget *WelcomeTutorialDialog::buildPage2()
{
    auto *page = new QWidget();
    auto *layout = startPage(page, 2, QStringLiteral("Organiza tus entrenamientos"));
    layout->addWidget(leadLabel(
        QStringLiteral("Elige la distribución que mejor se adapte a tus objetivos."), page));

    layout->addWidget(bodyLabel(
        QStringLiteral("Push, Pull y Legs es una forma de distribuir los ejercicios según "
                       "los principales grupos musculares."), page));
    layout->addWidget(tipCard(QStringLiteral("dumbbell"), QStringLiteral("Push"),
        QStringLiteral("Entrenamiento de empuje: pecho, hombros y tríceps."), page));
    layout->addWidget(tipCard(QStringLiteral("activity"), QStringLiteral("Pull"),
        QStringLiteral("Entrenamiento de tirón: espalda, deltoides posterior y bíceps."), page));
    layout->addWidget(tipCard(QStringLiteral("bolt"), QStringLiteral("Legs"),
        QStringLiteral("Entrenamiento de piernas: cuádriceps, femorales, glúteos, "
                       "aductores y pantorrillas."), page));
    layout->addWidget(bodyLabel(
        QStringLiteral("Esta distribución es opcional; puedes usar otras formas válidas."), page));
    layout->addStretch(1);
    return page;
}

QWidget *WelcomeTutorialDialog::buildPage3()
{
    auto *page = new QWidget();
    auto *layout = startPage(page, 3, QStringLiteral("Comienza con buenos hábitos"));
    layout->addWidget(leadLabel(
        QStringLiteral("Estas ideas ayudan a entrenar con constancia y seguridad."), page));

    layout->addWidget(tipCard(QStringLiteral("check"), QStringLiteral("Aprende la técnica"),
        QStringLiteral("Prioriza movimientos controlados antes de aumentar el peso."), page));
    layout->addWidget(tipCard(QStringLiteral("chart"), QStringLiteral("Progresa gradualmente"),
        QStringLiteral("Aumenta repeticiones o cargas cuando mantengas buena técnica."), page));
    layout->addWidget(tipCard(QStringLiteral("layers"), QStringLiteral("Entrena de forma equilibrada"),
        QStringLiteral("Incluye distintos grupos musculares y varía los ejercicios."), page));
    layout->addWidget(tipCard(QStringLiteral("clock"), QStringLiteral("Respeta la recuperación"),
        QStringLiteral("Deja tiempo suficiente entre sesiones exigentes."), page));
    layout->addWidget(tipCard(QStringLiteral("target"), QStringLiteral("No necesitas llegar siempre al fallo"),
        QStringLiteral("Puedes progresar dejando repeticiones en reserva."), page));
    layout->addStretch(1);
    return page;
}

QWidget *WelcomeTutorialDialog::buildPage4()
{
    auto *page = new QWidget();
    auto *layout = startPage(page, 4, QStringLiteral("Consejos para organizar tu rutina"));
    layout->addWidget(leadLabel(
        QStringLiteral("Agrupa ejercicios de forma sencilla, sin reglas rígidas."), page));

    layout->addWidget(tipCard(QStringLiteral("dumbbell"), QStringLiteral("Push"),
        QStringLiteral("Combina un ejercicio principal de pecho con hombro y tríceps."), page));
    layout->addWidget(tipCard(QStringLiteral("activity"), QStringLiteral("Pull"),
        QStringLiteral("Incluye tirón vertical y horizontal, bíceps y deltoides posterior."), page));
    layout->addWidget(tipCard(QStringLiteral("bolt"), QStringLiteral("Legs"),
        QStringLiteral("Trabaja cuádriceps, femorales, glúteos, aductores y pantorrillas."), page));
    layout->addWidget(bodyLabel(
        QStringLiteral("Una variante de sentadilla o prensa puede ser tu ejercicio principal."), page));
    layout->addWidget(bodyLabel(
        QStringLiteral("Si entrenas dos o tres días por semana, una rutina de cuerpo completo "
                       "también es una buena opción."), page));
    layout->addStretch(1);
    return page;
}

QWidget *WelcomeTutorialDialog::buildPage5()
{
    auto *page = new QWidget();
    auto *layout = startPage(page, 5, QStringLiteral("Tu entrenamiento, a tu manera"));
    layout->addWidget(leadLabel(
        QStringLiteral("Cuando termines, tu catálogo y tus rutinas estarán listos."), page));

    const QStringList steps = {
        QStringLiteral("Explora el catálogo de ejercicios."),
        QStringLiteral("Elige Push, Pull o Legs."),
        QStringLiteral("Selecciona los ejercicios que prefieras."),
        QStringLiteral("Configura series, repeticiones y pesos."),
        QStringLiteral("Registra tus entrenamientos."),
        QStringLiteral("Revisa tu progreso."),
    };
    for (int i = 0; i < steps.size(); ++i) {
        layout->addWidget(bodyLabel(QStringLiteral("%1. %2").arg(i + 1).arg(steps.at(i)), page));
    }

    auto *finalLabel = new QLabel(
        QStringLiteral("Lo importante es la constancia, no la perfección."), page);
    finalLabel->setObjectName(QStringLiteral("tutorialFinal"));
    finalLabel->setWordWrap(true);
    layout->addSpacing(10);
    layout->addWidget(finalLabel);
    layout->addStretch(1);
    return page;
}

void WelcomeTutorialDialog::goNext()
{
    if (m_pages && m_pages->currentIndex() < m_pages->count() - 1) {
        m_pages->setCurrentIndex(m_pages->currentIndex() + 1);
    }
}

void WelcomeTutorialDialog::goPrevious()
{
    if (m_pages && m_pages->currentIndex() > 0) {
        m_pages->setCurrentIndex(m_pages->currentIndex() - 1);
    }
}

void WelcomeTutorialDialog::skip()
{
    reject();
}

void WelcomeTutorialDialog::finish()
{
    accept();
}

void WelcomeTutorialDialog::updateControls()
{
    if (!m_pages) {
        return;
    }
    const int index = m_pages->currentIndex();
    const int last = m_pages->count() - 1;
    if (m_previousButton) {
        m_previousButton->setEnabled(index > 0);
    }
    if (m_nextButton) {
        m_nextButton->setVisible(index < last);
    }
    if (m_finishButton) {
        m_finishButton->setVisible(index == last);
    }
    if (m_progress) {
        m_progress->setValue(index + 1);
    }
    if (m_stepLabel) {
        m_stepLabel->setText(QStringLiteral("Paso %1 de %2").arg(index + 1).arg(m_pages->count()));
    }
}

} // namespace gymtrack
