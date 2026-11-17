#include "SidebarWidget.h"

#include "StyledButton.h"
#include "Theme.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace gymtrack {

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
    logoMark->setFixedSize(QSize(44, 44));
    auto *logoLayout = new QHBoxLayout(logoMark);
    logoLayout->setContentsMargins(0, 0, 0, 0);
    auto *logoIcon = new QLabel(logoMark);
    logoIcon->setPixmap(theme::icon(QStringLiteral("bolt"), QColor(QStringLiteral("#FFFFFF")), 26).pixmap(QSize(26, 26)));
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
                                        QColor(QStringLiteral("#F5F5F7")));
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

    auto *settingsButton = new StyledButton(QStringLiteral("Configuración"),
                                            QStringLiteral("settings"),
                                            QStringLiteral("navButton"),
                                            this,
                                            18,
                                            QColor(QStringLiteral("#9CA3AF")));
    settingsButton->setMinimumHeight(42);
    settingsButton->setToolTip(QStringLiteral("Configuración (demostración)"));
    connect(settingsButton, &QPushButton::clicked, this, []() {
        theme::showDemoNotice(nullptr,
                              QStringLiteral("La configuración estará disponible en una etapa posterior."));
    });
    root->addWidget(settingsButton);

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
    auto *footerTitle = new QLabel(QStringLiteral("Modo demostración"), footerCard);
    footerTitle->setObjectName(QStringLiteral("footerTitle"));
    auto *footerSubtitle = new QLabel(QStringLiteral("Datos ficticios · sin guardar"), footerCard);
    footerSubtitle->setObjectName(QStringLiteral("footerSubtitle"));
    footerText->addWidget(footerTitle);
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

} // namespace gymtrack
