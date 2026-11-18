#pragma once

#include <QFrame>

namespace gymtrack {

/* Panel visual de PR: filas compactas con datos ficticios fijos. */
class PersonalRecordsPanel : public QFrame
{
    Q_OBJECT

public:
    explicit PersonalRecordsPanel(QWidget *parent = nullptr);
};

} // namespace gymtrack
