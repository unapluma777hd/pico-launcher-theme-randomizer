#pragma once
#include "FileType/FileCover.h"
#include "FileType/BmpFileIconData.h"
#include "core/SharedPtr.h"

class FileInfo;
class InternalFileInfo;

class ICoverRepository
{
public:
    virtual ~ICoverRepository() = 0;

    virtual void Initialize() = 0;
    virtual FileCover* GetCoverForFile(
        const FileInfo& fileInfo, const InternalFileInfo* internalFileInfo) const = 0;
    virtual SharedPtr<BmpFileIconData> GetFolderIcon(const FileInfo& fileInfo) const = 0;
};

inline ICoverRepository::~ICoverRepository() { }
