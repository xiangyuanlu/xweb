#include "os_file.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>


OSFile::OSFile() {
    handle_ = -1;
    readOnly_ = true;
}

OSFile::~OSFile() {
    Close();
}

bool OSFile::IsOpen() {
    return handle_ >= 0;
}

E_ERROR_XTSDB OSFile::Open(const char *pPath, bool readOnly, bool create, bool noBuf) {
    //std::unique_lock<mutex> fileLock(fileMutex_);
    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ >= 0)
        return XTSDB_OPEN_FAIL;

    int flags = O_LARGEFILE | O_NOATIME;
    mode_t modes = 0;

    if (readOnly) {
        flags |= O_RDONLY;
    } else {
        flags |= O_RDWR;

        if (create) {
            flags |= O_CREAT;
            modes = S_IRUSR | S_IWUSR;
        }
    }

    if (noBuf) {
        flags |= O_DIRECT;
    }

    int tmpHandle = open(pPath, flags, modes);
    if (tmpHandle < 0)
        return XTSDB_OPEN_FAIL;

    this->handle_ = tmpHandle;
    this->readOnly_ = readOnly;
    return XTSDB_ERROR_NONE;
}

void OSFile::Close() {
    //std::unique_lock<mutex> fileLock(fileMutex_);
    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ >= 0) {
        if (!readOnly_)
            _Sync();

        close(handle_);
        handle_ = -1;
    }
}

E_ERROR_XTSDB OSFile::Read(void *pBuf, size_t count, size_t offset) {
    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ < 0)
        return XTSDB_ERROR_PARAM;
    if (offset > 0) {
        _Seek(offset);
    }

    ssize_t ret = read(handle_, pBuf, count);
    if (ret == count)
        return XTSDB_ERROR_NONE;

    return XTSDB_IOERR;
}

E_ERROR_XTSDB OSFile::Write(const void *pBuf, size_t count, size_t offset) {
    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ < 0)
        return XTSDB_ERROR_PARAM;

    if (readOnly_)
        return XTSDB_READ_FAIL;

    _Seek(offset);

    int retryCnt = 0;
    size_t needWrite = count;
    ssize_t ret = 0;
    const void *pTmp = pBuf;

    while (needWrite > 0 && (ret = write(handle_, pTmp, needWrite)) >= 0) {
        needWrite -= ret;
        pTmp = ((const char *) pTmp) + ret;

        if (ret == 0) {
            retryCnt++;
            if (retryCnt > 3)
                break;
        } else {
            retryCnt = 0;
        }
    }

    if (ret < 0) {
        return XTSDB_IOERR;
    }

    return XTSDB_ERROR_NONE;
}

size_t OSFile::FileSize() {
    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ < 0)
        return 0;

    return _FileSize();
}

E_ERROR_XTSDB OSFile::Grow(size_t bytes) {
    if (bytes <= 0)
        return XTSDB_ERROR_PARAM;

    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ < 0)
        return XTSDB_ERROR_PARAM;

    if (readOnly_)
        return XTSDB_READ_FAIL;

    int64_t newBytes = _FileSize() + bytes;

    if (ftruncate(handle_, newBytes) < 0) {
        return XTSDB_ERROR_NONE;
    }

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB OSFile::GrowTo(size_t bytes) {
    if (bytes <= 0)
        return XTSDB_ERROR_PARAM;

    std::lock_guard<mutex> fileLock(fileMutex_);
    if (handle_ < 0)
        return XTSDB_ERROR_PARAM;

    if (readOnly_)
        return XTSDB_READ_FAIL;

    size_t oldBytes = _FileSize();
    if (bytes <= oldBytes)
        return XTSDB_ERROR_NONE;

    if (ftruncate(handle_, bytes) < 0) {
        return XTSDB_ERROR_NONE;
    }

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB OSFile::_Sync() {
    if (handle_ < 0)
        return XTSDB_ERROR_PARAM;

    if (readOnly_)
        return XTSDB_READ_FAIL;

    if (fsync(handle_) < 0) {
        return XTSDB_IOERR;
    }

    return XTSDB_ERROR_NONE;
}

void OSFile::_Seek(size_t offset) {
    if (handle_ >= 0) {
        lseek(handle_, offset, SEEK_SET);
    }
}

size_t OSFile::_FileSize() {
    struct stat statbuf;
    if (handle_ < 0)
        return 0;

    if (fstat(handle_, &statbuf) < 0) {
        return 0;
    }

    return statbuf.st_size;
}


E_ERROR_XTSDB OSFile::OpenNoBuf(const char *pPath, bool readOnly) {
    return Open(pPath, readOnly, false, true);
}

E_ERROR_XTSDB OSFile::OpenNormal(const char *pPath, bool readOnly) {
    return Open(pPath, readOnly, false, false);
}

E_ERROR_XTSDB OSFile::OpenNew(const char *pPath) {
    return Open(pPath, false, true, false);
}

E_ERROR_XTSDB OSFile::Sync() {
    //std::unique_lock<mutex> fileLock(fileMutex_);
    std::lock_guard<mutex> fileLock(fileMutex_);
    return _Sync();
}

bool FileTool::FileExists(const char *pPath) {
    struct stat sbuf;
    if (stat(pPath, &sbuf) < 0)
        return false;

    return S_ISREG(sbuf.st_mode);
}

bool FileTool::PathExists(const char *pPath) {
    struct stat sbuf;
    if (stat(pPath, &sbuf) < 0)
        return false;

    return S_ISDIR(sbuf.st_mode);
}

E_ERROR_XTSDB FileTool::RemoveFile(const char *pFile) {
    if (pFile == nullptr)
        return XTSDB_ERROR_PARAM;

    if (unlink(pFile) < 0) {
        return XTSDB_ERROR_NONE;
    }

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB FileTool::Rename(const char *pSourceFile, const char *pDestFile) {
    if (pSourceFile == nullptr || pDestFile == nullptr)
        return XTSDB_ERROR_PARAM;

    if (rename(pSourceFile, pDestFile) < 0)
        return XTSDB_ERROR_NONE;

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB FileTool::MakePath(const char *pPath) {
    if (mkdir(pPath, S_IRWXU | S_IRWXG | S_IROTH) < 0)
        return XTSDB_IOERR;

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB FileTool::MakeParentPath(const char *pPath) {
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    char tmpPath[125];//MAX_PATH
    const char *pTmp = pPath;

    while (*pTmp != '\0') {
        if ((*pTmp == '\\' || *pTmp == '/') && (pTmp != pPath)) {
            tmpPath[(pTmp - pPath)] = '\0';
            if (!FileTool::PathExists(tmpPath)) {
                retVal = FileTool::MakePath(tmpPath);
                if (retVal != XTSDB_ERROR_NONE)
                    return retVal;
            }
        }

        tmpPath[(pTmp - pPath)] = *pTmp;
        pTmp++;
    }

    return XTSDB_ERROR_NONE;
}