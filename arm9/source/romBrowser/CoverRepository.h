#pragma once
#include "ICoverRepository.h"
#include "SdFolder.h"

class CoverRepository : public ICoverRepository
{
public:
    void Initialize() override;
    FileCover* GetCoverForFile(
        const FileInfo& fileInfo, const InternalFileInfo* internalFileInfo) const override;
    SharedPtr<BmpFileIconData> GetFolderIcon(const FileInfo& fileInfo) const override;

private:
    std::unique_ptr<SdFolder> _ndsCoversFolder;
    std::unique_ptr<SdFolder> _gbaCoversFolder;
    std::unique_ptr<SdFolder> _userCoversFolder;
    std::unique_ptr<SdFolder> _userIconsFolder;

    const SdFolder* GetCoverFolder(const char* coverFolderName) const;
};
