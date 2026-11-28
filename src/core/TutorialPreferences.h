#pragma once

#include <QSettings>

namespace gymtrack {
namespace tutorial {

/* Única preferencia local del onboarding. No se usa SQLite para esto. */
inline constexpr const char *CompletedKey = "onboarding/completed";

bool isCompleted(const QSettings &settings);
void markCompleted(QSettings &settings, bool completed = true);

} // namespace tutorial
} // namespace gymtrack
