#pragma once
#include "common.h"
#include <memory>
#include "FileInfo.h"
#include "FileType/FileCover.h"
#include "FileType/BmpFileIcon.h"
#include "ICoverRepository.h"
#include "core/AtomicSharedPtr.h"
#include "FileType/InternalFileInfo.h"

class FileInfoManager
{
public:
    FileInfoManager(std::unique_ptr<const FileInfo*[]> items, u32 itemCount, const ICoverRepository& coverRepository);
    ~FileInfoManager();

    const InternalFileInfo* GetInternalFileInfo(int index)
    {
        return _extraFileInfo[index].internalFileInfo;
    }

    SharedPtr<FileCover> GetFileCover(int index)
    {
        return _extraFileInfo[index].fileCover.Lock();
    }

    /// Returns the custom icon of a folder, or nullptr when it has none.
    std::unique_ptr<FileIcon> CreateCustomIcon(int index)
    {
        auto iconData = _extraFileInfo[index].folderIcon.Lock();
        if (!iconData.IsValid())
            return nullptr;
        return std::make_unique<BmpFileIcon>(std::move(iconData));
    }

    void LoadFileInfo(int index);

    void ReleaseFileInfo(int index);

    int GetItemIndex(const char* fileName);

    const FileInfo& GetItem(int index) const { return *_items[index]; }
    u32 GetItemCount() const { return _itemCount; }

private:
    struct ExtraFileInfo
    {
        const InternalFileInfo* internalFileInfo;
        AtomicSharedPtr<FileCover> fileCover;
        AtomicSharedPtr<BmpFileIconData> folderIcon;
    };

    std::unique_ptr<const FileInfo*[]> _items;
    u32 _itemCount;
    std::unique_ptr<ExtraFileInfo[]> _extraFileInfo;
    const ICoverRepository& _coverRepository;
};