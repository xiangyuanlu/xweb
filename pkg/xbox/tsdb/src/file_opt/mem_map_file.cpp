#include "mem_map_file.h"
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

MemMapFile::MemMapFile() {
    fileHandle_ = -1;
    pBase_ = nullptr;
    fileSize_ = 0;
    readOnly_ = true;
}

MemMapFile::~MemMapFile() {
    if (pBase_ != nullptr) {
        delete[] pBase_;  pBase_ = nullptr;
    }
    Close();
}

bool MemMapFile::IsOpened() {
    return pBase_ != nullptr;
}

E_ERROR_XTSDB MemMapFile::Open1(const char *pFilePath, bool readOnly) {
    if (fileHandle_ >= 0 || pBase_ != nullptr)
        return XTSDB_OPEN_FAIL;

    readOnly_ = readOnly;
    int flags = O_LARGEFILE | O_NOATIME;
    if (readOnly)
        flags |= O_RDONLY;
    else
        flags |= O_RDWR;

    int tmpHandle = open(pFilePath, flags);
    if (tmpHandle < 0) {
        return XTSDB_IOERR;
    }

    struct stat sbuf;
    if (fstat(tmpHandle, &sbuf) < 0) {
        close(tmpHandle);
        return XTSDB_IOERR;
    }

    fileSize_ = sbuf.st_size;

    //void* pTmpAddr = mmap(nullptr, fileSize_,
    //  (readOnly ? PROT_READ : PROT_READ | PROT_WRITE), MAP_SHARED, tmpHandle, 0);
    //if (pTmpAddr == MAP_FAILED)
    //{
    //  close(tmpHandle);
    //  return XTSDB_IOERR;
    //}

    fileHandle_ = tmpHandle;
    //pBase_ = pTmpAddr;
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB MemMapFile::Open(const char *pPath, bool readOnly) {
    //std::unique_lock<mutex> fileLock(fileMutex_);
    if (fileHandle_ >= 0)
        return XTSDB_OPEN_FAIL;

    int flags = O_LARGEFILE | O_NOATIME;
    mode_t modes = 0;

    if (readOnly) {
        flags |= O_RDONLY;
    } else {
        flags |= O_RDWR;
    }

    int tmpHandle = open(pPath, flags, modes);
    if (tmpHandle < 0)
        return XTSDB_OPEN_FAIL;

    struct stat sbuf;
    if (fstat(tmpHandle, &sbuf) < 0) {
        close(tmpHandle);
        return XTSDB_IOERR;
    }

    fileSize_ = sbuf.st_size;

    this->fileHandle_ = tmpHandle;
    this->readOnly_ = readOnly;
    return XTSDB_ERROR_NONE;
}

uint8_t *MemMapFile::GetBaseAddr() {
    if (fileHandle_ < 0) {
        return nullptr;
    }
    pBase_ = new uint8_t[fileSize_];
    read(fileHandle_, pBase_, fileSize_);
    //void* pTmpAddr = mmap(nullptr, fileSize_,
    //                      (readOnly_ ? PROT_READ : PROT_READ | PROT_WRITE), MAP_SHARED, fileHandle_, 0);
    //if (pTmpAddr == MAP_FAILED)
    //{
    //    return nullptr;
    //}
    //pBase_ = pTmpAddr;
    return static_cast<uint8_t *>(pBase_);
}

E_ERROR_XTSDB MemMapFile::Sync() {
    if (msync(pBase_, fileSize_, MS_SYNC) != 0) {
        return XTSDB_IOERR;
    }
    if (munmap(pBase_, fileSize_) < 0) {
        //LOG_ERROR("munmap failed, ");
    }
    pBase_ = nullptr;
    return XTSDB_ERROR_NONE;
}


E_ERROR_XTSDB MemMapFile::GrowFile(size_t growSize) {
    if (readOnly_)
        return XTSDB_WRITE_FAIL;

    size_t newSize = fileSize_ + growSize;
    if (ftruncate(fileHandle_, newSize) < 0) {
        return XTSDB_IOERR;
    }

    void *pTmpAddr = mmap(nullptr, newSize, (PROT_READ | PROT_WRITE),
                          MAP_SHARED, fileHandle_, 0);
    if (pTmpAddr == MAP_FAILED) {
        return XTSDB_IOERR;
    }

    munmap(pBase_, fileSize_);

    fileSize_ = newSize;
    pBase_ = pTmpAddr;
    return XTSDB_ERROR_NONE;
}

void MemMapFile::Close() {
    if (pBase_ != nullptr) {
        //Sync();
        //if (munmap(pBase_, fileSize_) < 0)
        //{
        //  //LOG_ERROR("munmap failed, ");
        //}
//
        //pBase_ = nullptr;
    }

    if (fileHandle_ >= 0) {
        close(fileHandle_);
        fileHandle_ = -1;
    }
}

