#include "PersonalRecordsPanel.h"

#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace gymtrack {

PersonalRecordsPanel::PersonalRecordsPanel(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("panel"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("Récords personales (PR)"), this);
    title->setObjectName(QStringLiteral("panelTitle"));
    auto *hint = new QLabel(QStringLiteral("Datos ficticios"), this);
    hint->setObjectName(QStringLiteral("mutedLabel"));
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(hint);
    header->addWidget(theme::demoBadge(this));

    layout->addLayout(header);

    struct Record {
        const char *name;
        const char *meta;
        const char *value;
        const char *icon;
    };
    const Record records[] = {
        {"Press de banca", "Pecho · 3 series", "100 kg", "dumbbell"},
        {"Press inclinado", "Pecho · 3 series", "80 kg", "target"},
        {"Dominadas", "Espalda · 4 series", "12 reps", "activity"},
    };

    for (const Record &record : records) {
        auto *row = new QFrame(this);
        row->setObjectName(QStringLiteral("prRow"));
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(2, 10, 2, 10);
        rowLayout->setSpacing(10);

        auto *iconLabel = new QLabel(row);
        iconLabel->setFixedSize(QSize(28, 28));
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setPixmap(theme::icon(QString::fromUtf8(record.icon),
                                         theme::color::red(), 16).pixmap(QSize(16, 16)));
        iconLabel->setStyleSheet(QStringLiteral(
            "background-color: #202020; border-radius: 8px;"));

        auto *textColumn = new QVBoxLayout();
        textColumn->setSpacing(2);
        auto *name = new QLabel(QString::fromUtf8(record.name), row);
        name->setObjectName(QStringLiteral("prName"));
        auto *meta = new QLabel(QString::fromUtf8(record.meta), row);
        meta->setObjectName(QStringLiteral("prMeta"));
        textColumn->addWidget(name);
        textColumn->addWidget(meta);

        auto *value = new QLabel(QString::fromUtf8(record.value), row);
        value->setObjectName(QStringLiteral("prValue"));
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        rowLayout->addWidget(iconLabel);
        rowLayout->addLayout(textColumn, 1);
        rowLayout->addWidget(value);
        layout->addWidget(row);
    }

    layout->addStretch(1);
}

} // namespace gymtrack
