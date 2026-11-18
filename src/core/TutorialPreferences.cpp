#include "TutorialPreferences.h"

#include <QString>

namespace gymtrack {
namespace tutorial {

bool isCompleted(const QSettings &settings)
{
    return settings.value(QString::fromLatin1(CompletedKey), false).toBool();
}

void markCompleted(QSettings &settings, bool completed)
{
    settings.setValue(QString::fromLatin1(CompletedKey), completed);
    settings.sync();
}

} // namespace tutorial
} // namespace gymtrack
