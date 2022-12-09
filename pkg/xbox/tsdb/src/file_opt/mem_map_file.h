#pragma once

#include "xtsdb_define.h"

class MemMapFile {
public:
    MemMapFile();

    ~MemMapFile();

    bool IsOpened();

    E_ERROR_XTSDB Open1(const char *pFilePath, bool readOnly);
    E_ERROR_XTSDB Open(const char *pFilePath, bool readOnly);

    uint8_t *GetBaseAddr();// { return static_cast<uint8_t *>(pBase_); }

    size_t MemMapSize() const { return fileSize_; }

    E_ERROR_XTSDB Sync();

    E_ERROR_XTSDB GrowFile(size_t growSize);

    void Close();

private:
    int fileHandle_;
    void *pBase_;
    size_t fileSize_;
    bool readOnly_;
};
