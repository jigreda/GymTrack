#pragma once

#include <QFrame>
#include "services/ProgressStatistics.h"

namespace gymtrack {

/* Máximos reales por ejercicio. */
class PersonalRecordsPanel : public QFrame
{
    Q_OBJECT

public:
    explicit PersonalRecordsPanel(QWidget *parent = nullptr);
    void setRecords(const QMap<QString, services::PersonalRecord> &records);
};

} // namespace gymtrack
