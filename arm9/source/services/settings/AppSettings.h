#pragma once
#include <memory>
#include "core/String.h"
#include "RomBrowserDisplaySettings.h"
#include "FileAssociation.h"

class AppSettings
{
public:
    String<char, 16> language = "english";
    String<char, 64> theme = "material";
    std::unique_ptr<String<char, 64>[]> randomThemes;
    u32 numberOfRandomThemes = 0;
    /// Names of files and folders that the rom browser does not show.
    std::unique_ptr<String<char, 256>[]> hiddenItems;
    u32 numberOfHiddenItems = 0;
    String<char, 256> lastUsedFilePath = "";
    RomBrowserDisplaySettings romBrowserDisplaySettings;

    std::unique_ptr<FileAssociation[]> fileAssociations;
    u32 numberOfFileAssociations = 0;
};