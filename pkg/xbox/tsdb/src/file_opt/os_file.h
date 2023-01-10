#pragma once

#include "xtsdb_define.h"

class OSFile {
public:
    OSFile();

    ~OSFile();

    bool IsOpen();

    bool ReadOnly() { return readOnly_; }

    E_ERROR_XTSDB Open(const char *pPath, bool readOnly, bool create, bool noBuf);

    E_ERROR_XTSDB OpenNoBuf(const char *pPath, bool readOnly);

    E_ERROR_XTSDB OpenNormal(const char *pPath, bool readOnly);

    E_ERROR_XTSDB OpenNew(const char *pPath);

    void Close();

    E_ERROR_XTSDB Read(void *pBuf, size_t count, size_t offset);

    E_ERROR_XTSDB Write(const void *pBuf, size_t count, size_t offset);

    E_ERROR_XTSDB Sync();

    size_t FileSize();

    E_ERROR_XTSDB Grow(size_t bytes);

    E_ERROR_XTSDB GrowTo(size_t bytes);

private:
    E_ERROR_XTSDB _Sync();

    void _Seek(size_t offset);

    size_t _FileSize();

private:
    int handle_;
    bool readOnly_;
    mutex fileMutex_;
    string path_;
};


class FileTool {
public:
    static bool FileExists(const char *pPath);

    static bool PathExists(const char *pPath);

    static E_ERROR_XTSDB RemoveFile(const char *pFile);

    static E_ERROR_XTSDB Rename(const char *pSourceFile, const char *pDestFile);

    static E_ERROR_XTSDB MakePath(const char *pPath);

    static E_ERROR_XTSDB MakeParentPath(const char *pPath);
};

