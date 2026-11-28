#include "PersonalRecordsPanel.h"

#include <QLabel>
#include <QVBoxLayout>

namespace gymtrack {

PersonalRecordsPanel::PersonalRecordsPanel(QWidget *parent) : QFrame(parent)
{
    setObjectName(QStringLiteral("panel"));
    new QVBoxLayout(this);
    setRecords({});
}

void PersonalRecordsPanel::setRecords(const QMap<QString, services::PersonalRecord> &records)
{
    auto *box = qobject_cast<QVBoxLayout *>(layout());
    while (auto *item = box->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    auto *title = new QLabel(QStringLiteral("Récords · peso realizado"), this);
    title->setObjectName(QStringLiteral("panelTitle"));
    box->addWidget(title);
    if (records.isEmpty()) box->addWidget(new QLabel(QStringLiteral("Registra tu primer entrenamiento."), this));
    for (const auto &record : records) {
        auto *label = new QLabel(QStringLiteral("%1\n%2 kg · %3")
            .arg(record.name).arg(record.weightGrams / 1000.0, 0, 'f', 3).arg(record.date.toString(Qt::ISODate)), this);
        label->setWordWrap(true);
        box->addWidget(label);
    }
    box->addStretch();
}

} // namespace gymtrack
