#include "common.h"
#include <string.h>
#include "core/StringUtil.h"
#include "core/mini-printf.h"
#include "fat/Directory.h"
#include "fat/File.h"
#include "FileType/BmpHeader.h"
#include "FileType/NullFileTypeProvider.h"
#include "FileType/BmpFileCover.h"
#include "FileType/InternalFileInfo.h"
#include "SdFolderFactory.h"
#include "CoverRepository.h"

static bool isValidBmp(const FastFileRef& fileRef, u32 width, u32 height, u32 bpp)
{
    const auto file = std::make_unique<File>();
    file->Open(fileRef, FA_READ);
    u8 header[54];
    return file->ReadExact(header, sizeof(header)) && BmpHeader::Validate(header, width, height, bpp);
}

// Looks for imageName inside the folder itself first, and then for
// <folder name>.bmp in the user folder. Only returns valid images.
static bool findFolderImage(const FileInfo& folder, const char* imageName,
    const SdFolder* userFolder, u32 width, u32 height, u32 bpp, FastFileRef& result)
{
    // relative to the directory that is being browsed
    auto directory = std::make_unique<Directory>();
    if (directory->Open(folder.GetFileName()) == FR_OK)
    {
        auto fileInfo = std::make_unique<FILINFO>();
        while (directory->Read(fileInfo.get()) == FR_OK && fileInfo->fname[0] != 0)
        {
            if (!(fileInfo->fattrib & AM_DIR) && !strcasecmp(fileInfo->fname, imageName))
            {
                FastFileRef fileRef(directory->GetFatFsDirectory(), fileInfo.get());
                if (isValidBmp(fileRef, width, height, bpp))
                {
                    result = fileRef;
                    return true;
                }
                break;
            }
        }
    }

    if (userFolder)
    {
        char nameBuffer[256];
        mini_snprintf(nameBuffer, sizeof(nameBuffer), "%s.bmp", folder.GetFileName());
        const FileInfo* userFile = userFolder->BinarySearch(nameBuffer);
        if (userFile && isValidBmp(userFile->GetFastFileRef(), width, height, bpp))
        {
            result = userFile->GetFastFileRef();
            return true;
        }
    }

    return false;
}

void CoverRepository::Initialize()
{
    NullFileTypeProvider fileTypeProvider;
    _ndsCoversFolder = SdFolderFactory(&fileTypeProvider).CreateFromPath("/_pico/covers/nds");
    if (_ndsCoversFolder)
    {
        _ndsCoversFolder->SortByNameInPlace();
    }
    _gbaCoversFolder = SdFolderFactory(&fileTypeProvider).CreateFromPath("/_pico/covers/gba");
    if (_gbaCoversFolder)
    {
        _gbaCoversFolder->SortByNameInPlace();
    }
    _userCoversFolder = SdFolderFactory(&fileTypeProvider).CreateFromPath("/_pico/covers/user");
    if (_userCoversFolder)
    {
        _userCoversFolder->SortByNameInPlace();
    }
    _userIconsFolder = SdFolderFactory(&fileTypeProvider).CreateFromPath("/_pico/icons/user");
    if (_userIconsFolder)
    {
        _userIconsFolder->SortByNameInPlace();
    }
}

FileCover* CoverRepository::GetCoverForFile(const FileInfo& fileInfo, const InternalFileInfo* internalFileInfo) const
{
    char nameBuffer[256];
    const auto& fileType = fileInfo.GetFileType();

    if (fileType->GetClassification() != FileTypeClassification::Folder)
    {
        const FileInfo* coverFile = nullptr;

        // Try to get a cover based on the filename in the user folder
        if (_userCoversFolder)
        {
            u32 length = StringUtil::Copy(nameBuffer, fileInfo.GetFileName(), sizeof(nameBuffer) - 5);
            nameBuffer[length + 0] = '.';
            nameBuffer[length + 1] = 'b';
            nameBuffer[length + 2] = 'm';
            nameBuffer[length + 3] = 'p';
            nameBuffer[length + 4] = 0;
            coverFile = _userCoversFolder->BinarySearch(nameBuffer);
        }

        // Try to get a cover based on an internal game code
        if (!coverFile && internalFileInfo)
        {
            const auto* coverFolder = GetCoverFolder(fileType->GetShortName());
            if (coverFolder)
            {
                const char* gameCode = internalFileInfo->GetGameCode();
                if (gameCode)
                {
                    u32 length = StringUtil::Copy(nameBuffer, gameCode, sizeof(nameBuffer) - 5);
                    nameBuffer[length + 0] = '.';
                    nameBuffer[length + 1] = 'b';
                    nameBuffer[length + 2] = 'm';
                    nameBuffer[length + 3] = 'p';
                    nameBuffer[length + 4] = 0;
                }

                coverFile = coverFolder->BinarySearch(nameBuffer);
            }
        }

        if (coverFile)
        {
            return new BmpFileCover(coverFile->GetFastFileRef());
        }

        if (!coverFile && internalFileInfo)
        {
            auto cover = internalFileInfo->CreateGameCover();
            if (cover)
            {
                return cover;
            }
        }
    }

    if (fileType->GetClassification() == FileTypeClassification::Folder)
    {
        FastFileRef coverRef;
        if (findFolderImage(fileInfo, "cover.bmp", _userCoversFolder.get(), 128, 96, 8, coverRef))
            return new BmpFileCover(coverRef);
    }

    return fileType->CreateFileCover(fileInfo.GetFileName());
}

SharedPtr<BmpFileIconData> CoverRepository::GetFolderIcon(const FileInfo& fileInfo) const
{
    FastFileRef iconRef;
    if (fileInfo.GetFileType()->GetClassification() != FileTypeClassification::Folder ||
        !findFolderImage(fileInfo, "icon.bmp", _userIconsFolder.get(), 32, 32, 4, iconRef))
    {
        return nullptr;
    }

    auto iconData = SharedPtr<BmpFileIconData>::MakeShared(iconRef);
    if (!iconData->IsValid())
        return nullptr;
    return iconData;
}

const SdFolder* CoverRepository::GetCoverFolder(const char* coverFolderName) const
{
    if (!strcmp(coverFolderName, "nds"))
    {
        return _ndsCoversFolder.get();
    }
    else if (!strcmp(coverFolderName, "gba"))
    {
        return _gbaCoversFolder.get();
    }
    else
    {
        return nullptr;
    }
}
