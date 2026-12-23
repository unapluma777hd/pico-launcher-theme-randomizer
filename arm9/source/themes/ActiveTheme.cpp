#include "common.h"
#include <string.h>
#include "core/String.h"
#include "fat/Directory.h"
#include "ThemeInfoFactory.h"
#include "ActiveTheme.h"

#define MAX_CANDIDATES  64

typedef String<TCHAR, 64> FolderName;

static bool isValidTheme(const TCHAR* folderName)
{
    return ThemeInfoFactory().CreateFromThemeFolder(folderName) != nullptr;
}

// Fills candidates with the theme folders found on the sd card
static u32 listThemeFolders(FolderName* candidates)
{
    Directory directory;
    if (directory.Open("/_pico/themes") != FR_OK)
        return 0;

    u32 count = 0;
    auto fileInfo = std::make_unique<FILINFO>();
    while (count < MAX_CANDIDATES)
    {
        if (directory.Read(fileInfo.get()) != FR_OK || fileInfo->fname[0] == 0)
            break;

        if ((fileInfo->fattrib & AM_DIR) && !(fileInfo->fattrib & AM_HID) && fileInfo->fname[0] != '.')
            candidates[count++] = static_cast<const TCHAR*>(fileInfo->fname);
    }
    return count;
}

// Picks a random candidate that has a readable theme.json
static bool pickTheme(FolderName* candidates, u32 count, FolderName& result)
{
    while (count > 0)
    {
        u32 index = gRandomGenerator->NextU32(count);
        if (isValidTheme(candidates[index]))
        {
            result = candidates[index].GetString();
            return true;
        }
        candidates[index] = candidates[--count].GetString();
    }
    return false;
}

const TCHAR* GetActiveThemeFolder(const AppSettings& appSettings)
{
    if (strcasecmp(appSettings.theme.GetString(), "random") != 0)
        return appSettings.theme.GetString();

    static FolderName sPickedTheme;
    static bool sPicked = false;
    if (sPicked)
        return sPickedTheme.GetString();

    auto candidates = std::make_unique<FolderName[]>(MAX_CANDIDATES);
    bool found = false;

    u32 count = 0;
    for (u32 i = 0; i < appSettings.numberOfRandomThemes && count < MAX_CANDIDATES; i++)
        candidates[count++] = appSettings.randomThemes[i].GetString();
    found = pickTheme(candidates.get(), count, sPickedTheme);

    // empty list, or none of the listed themes exist: use all themes
    if (!found)
        found = pickTheme(candidates.get(), listThemeFolders(candidates.get()), sPickedTheme);

    if (!found)
        sPickedTheme = "material";

    sPicked = true;
    return sPickedTheme.GetString();
}
