#pragma once
#include "common.h"
#include "services/settings/AppSettings.h"

/// Returns the theme folder to use. When the theme setting is "random",
/// one is picked the first time and kept until the launcher is restarted.
const TCHAR* GetActiveThemeFolder(const AppSettings& appSettings);
