#include "SidebarWidget.h"

#include "StyledButton.h"
#include "Theme.h"

#include <QButtonGroup>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRectF>
#include <QScreen>
#include <QVBoxLayout>

namespace gymtrack {

namespace {

/* Escala el logo manteniendo la proporción y recorta esquinas redondeadas. */
QPixmap scaledLogo(const QSize &logicalSize, qreal radius)
{
    QPixmap source(QStringLiteral(":/images/logo.png"));
    if (source.isNull()) {
        return {};
    }

    const qreal dpr = QGuiApplication::primaryScreen()
            ? QGuiApplication::primaryScreen()->devicePixelRatio()
            : 1.0;
    const QSize pixelSize = QSize(static_cast<int>(logicalSize.width() * dpr),
                                  static_cast<int>(logicalSize.height() * dpr));

    QPixmap scaled = source.scaled(pixelSize,
                                   Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation);
    QPixmap result(pixelSize);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(QRectF(QPointF(0, 0), pixelSize), radius * dpr, radius * dpr);
    painter.setClipPath(clipPath);
    painter.drawPixmap((pixelSize.width() - scaled.width()) / 2,
                       (pixelSize.height() - scaled.height()) / 2,
                       scaled);
    painter.end();

    result.setDevicePixelRatio(dpr);
    return result;
}

} // namespace

SidebarWidget::SidebarWidget(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("sidebar"));
    setFixedWidth(252);
    buildUi();
    setActiveIndex(Dashboard);
}

void SidebarWidget::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 22, 18, 18);
    root->setSpacing(6);

    // --- Logotipo ---
    auto *logoRow = new QHBoxLayout();
    logoRow->setSpacing(12);

    auto *logoMark = new QFrame(this);
    logoMark->setObjectName(QStringLiteral("logoMark"));
    logoMark->setFixedSize(QSize(48, 48));
    auto *logoLayout = new QHBoxLayout(logoMark);
    logoLayout->setContentsMargins(3, 3, 3, 3);
    auto *logoIcon = new QLabel(logoMark);
    logoIcon->setPixmap(scaledLogo(QSize(42, 42), 11.0));
    logoIcon->setAlignment(Qt::AlignCenter);
    logoLayout->addWidget(logoIcon);

    auto *brandColumn = new QVBoxLayout();
    brandColumn->setSpacing(0);
    auto *brandRow = new QHBoxLayout();
    brandRow->setSpacing(0);
    auto *brandGym = new QLabel(QStringLiteral("GYM"), this);
    brandGym->setObjectName(QStringLiteral("brandNameAccent"));
    auto *brandTrack = new QLabel(QStringLiteral("TRACK"), this);
    brandTrack->setObjectName(QStringLiteral("brandName"));
    brandRow->addWidget(brandGym);
    brandRow->addWidget(brandTrack);

    auto *tagline = new QLabel(QStringLiteral("POWERPULSE DASHBOARD"), this);
    tagline->setObjectName(QStringLiteral("brandTagline"));

    brandColumn->addLayout(brandRow);
    brandColumn->addWidget(tagline);
    logoRow->addWidget(logoMark);
    logoRow->addLayout(brandColumn);
    root->addLayout(logoRow);

    root->addSpacing(26);

    auto *sectionLabel = new QLabel(QStringLiteral("MENÚ PRINCIPAL"), this);
    sectionLabel->setObjectName(QStringLiteral("navSectionLabel"));
    root->addWidget(sectionLabel);
    root->addSpacing(6);

    // --- Botones de navegación ---
    m_navigationGroup = new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);

    struct NavItem {
        const char *text;
        const char *iconKey;
    };
    const NavItem items[] = {
        {QT_TR_NOOP("Inicio"), "home"},
        {QT_TR_NOOP("Ejercicios"), "dumbbell"},
        {QT_TR_NOOP("Rutinas"), "layers"},
        {QT_TR_NOOP("Progreso"), "chart"},
    };

    for (int i = 0; i < 4; ++i) {
        auto *button = new StyledButton(tr(items[i].text),
                                        QString::fromUtf8(items[i].iconKey),
                                        QStringLiteral("navButton"),
                                        this,
                                        20,
                                        theme::color::text());
        button->setCheckable(true);
        button->setMinimumHeight(46);
        button->setToolTip(tr(items[i].text));
        m_navigationGroup->addButton(button, i);
        m_buttons.append(button);
        root->addWidget(button);
    }

    root->addStretch(1);
    root->addWidget(theme::divider(this));
    root->addSpacing(12);

    auto *backupButton = new StyledButton(QStringLiteral("Respaldar datos"),
                                          QStringLiteral("save"),
                                          QStringLiteral("navButton"),
                                          this,
                                          18,
                                          theme::color::muted());
    backupButton->setObjectName(QStringLiteral("backupDatabaseButton"));
    backupButton->setMinimumHeight(42);
    backupButton->setToolTip(QStringLiteral("Crear una copia de seguridad de la base SQLite"));
    connect(backupButton, &QPushButton::clicked, this, &SidebarWidget::backupRequested);
    root->addWidget(backupButton);

    auto *helpButton = new StyledButton(QStringLiteral("Guía rápida"),
                                        QStringLiteral("activity"),
                                        QStringLiteral("navButton"),
                                        this,
                                        18,
                                        theme::color::muted());
    helpButton->setMinimumHeight(42);
    helpButton->setToolTip(QStringLiteral("Volver a ver el tutorial de bienvenida"));
    connect(helpButton, &QPushButton::clicked, this, &SidebarWidget::tutorialRequested);
    root->addWidget(helpButton);

    root->addSpacing(12);

    auto *footerCard = new QFrame(this);
    footerCard->setObjectName(QStringLiteral("sidebarFooterCard"));
    auto *footerLayout = new QHBoxLayout(footerCard);
    footerLayout->setContentsMargins(12, 10, 12, 10);
    footerLayout->setSpacing(10);

    auto *dot = new QFrame(footerCard);
    dot->setObjectName(QStringLiteral("statusDot"));
    dot->setFixedSize(QSize(8, 8));

    auto *footerText = new QVBoxLayout();
    footerText->setSpacing(2);
    m_footerTitle = new QLabel(QStringLiteral("Perfil local"), footerCard);
    m_footerTitle->setObjectName(QStringLiteral("footerTitle"));
    auto *footerSubtitle = new QLabel(QStringLiteral("SQLite · guardado en tu equipo"), footerCard);
    footerSubtitle->setObjectName(QStringLiteral("footerSubtitle"));
    footerText->addWidget(m_footerTitle);
    footerText->addWidget(footerSubtitle);

    footerLayout->addWidget(dot);
    footerLayout->addLayout(footerText);
    root->addWidget(footerCard);

    connect(m_navigationGroup, &QButtonGroup::idClicked, this, &SidebarWidget::screenRequested);
}

void SidebarWidget::setActiveIndex(int index)
{
    if (index < 0 || index >= m_buttons.size()) {
        return;
    }
    if (auto *button = m_navigationGroup->button(index)) {
        button->setChecked(true);
    }
}

void SidebarWidget::setProfileName(const QString &name)
{
    if (m_footerTitle && !name.trimmed().isEmpty()) {
        m_footerTitle->setText(name.trimmed());
    }
}

} // namespace gymtrack
