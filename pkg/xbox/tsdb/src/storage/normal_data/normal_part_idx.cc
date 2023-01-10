#include <algorithm>

#include "normal_part_idx.h"
#include "common/file.h"

typedef struct _NormalIdxMeta {
    char fileTitle[FILE_TYPE_STR_LEN];
    uint32_t partCode;
    char padding[8];
    uint32_t crc_;
} NormalIdxMeta;

typedef struct _NormalIdxItem {
    int64_t spotId;
    int64_t idxTs;
    int32_t pageNo;
    char padding[8];
    uint32_t crc_;
} NormalIdxItem;

bool MemPageIdxSortComp(const MemPageIdx &idxA, const MemPageIdx &idxB) {
    return idxA.tstamp < idxB.tstamp;
}

size_t PageIdxBinarySearch(const vector<MemPageIdx> *pIdxVec, uint32_t ts) {
    if (pIdxVec->empty())
        return 0;

    if (pIdxVec->begin()->tstamp >= ts)
        return 0;

    if (pIdxVec->back().tstamp <= ts)
        return (pIdxVec->size() - 1);

    int lwr = 0;
    int upr = static_cast<int>(pIdxVec->size()) - 1;
    int idx = 0;

    while (lwr <= upr) {
        idx = (lwr + upr) / 2;
        if ((*pIdxVec)[idx].tstamp > ts)
            upr = idx - 1;
        else if ((*pIdxVec)[idx + 1].tstamp > ts)
            break;
        else
            lwr = idx + 1;
    }

    return idx;
}

NormalPartIdx::NormalPartIdx() {
    m_curPos = 0;
    m_bgDayTs = 0;
    m_edDayTs = 0;
    m_readOnly = true;
    m_maxPageNo = 0;
}

NormalPartIdx::~NormalPartIdx() {
    for (auto devIt = m_idxMap.begin(); devIt != m_idxMap.end(); devIt++) {
        delete devIt->second;
    }
    m_idxMap.clear();
    m_idxFile.Close();
}

E_ERROR_XTSDB NormalPartIdx::Create(const char *pPath, uint32_t partCode) {
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    OSFile osFile;
    NormalIdxMeta idxMeta;

    if (partCode > 365 * 10000)
        return XTSDB_ERROR_PARAM;

    retVal = osFile.OpenNew(pPath);
    if (retVal != XTSDB_ERROR_NONE)
        return retVal;

    do {
        retVal = osFile.GrowTo(NORMALIDX_FILE_BLOCK_SIZE);
        if (retVal != XTSDB_ERROR_NONE)
            break;

        memset(&idxMeta, 0, sizeof(NormalIdxMeta));
        strncpy(idxMeta.fileTitle, NORMALIDX_FILE_TYPE_STR, sizeof(idxMeta.fileTitle));
        idxMeta.partCode = partCode;
        idxMeta.crc_ = 0;//StringTool::CRC32(&idxMeta, (sizeof(NormalIdxMeta) - 4));

        retVal = osFile.Write(&idxMeta, sizeof(NormalIdxMeta), 0);
    } while (false);

    osFile.Close();
    if (retVal != XTSDB_ERROR_NONE) {
        File::Delete(pPath);
    }

    return retVal;
}

E_ERROR_XTSDB NormalPartIdx::Open(const char *pPath, bool readOnly) {
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    m_curPos = 0;
    m_bgDayTs = 0;
    m_edDayTs = 0;
    m_maxPageNo = 0;
    m_readOnly = readOnly;
    m_idxPath = pPath;

    std::unique_lock<mutex> idxLock(m_idxMutex);
    std::unique_lock<mutex> fileLock(m_fileMutex);

    retVal = m_idxFile.OpenNormal(pPath, readOnly);
    if (retVal != XTSDB_ERROR_NONE)
        return retVal;

    size_t fileSize = m_idxFile.FileSize();
    if (fileSize % NORMALIDX_FILE_BLOCK_SIZE != 0) {
        return XTSDB_FILE_CHECK_FAILED;
    }

    m_curPos = sizeof(NormalIdxMeta);
    char *pTmpBuf = new(std::nothrow)char[NORMALIDX_FILE_BLOCK_SIZE];
    if (pTmpBuf == nullptr)
        return XTSDB_OPEN_FAIL;

    retVal = m_idxFile.Read(pTmpBuf, NORMALIDX_FILE_BLOCK_SIZE, 0);
    if (retVal != XTSDB_ERROR_NONE) {
        delete pTmpBuf;
        return retVal;
    }

    //1.1 验证索引文件
    const NormalIdxMeta *pMeta = (const NormalIdxMeta *) pTmpBuf;
    if (pMeta->crc_ != 0) {
        delete pTmpBuf;
        return XTSDB_FILE_CHECK_FAILED;
    }

    //1.2 验证文件版本
    if (strncmp(pMeta->fileTitle, NORMALIDX_FILE_TYPE_STR, FILE_TYPE_STR_LEN) != 0) {
        delete pTmpBuf;
        return XTSDB_FILE_CHECK_FAILED;
    }

    //1.2 验证开始文件所属天
    if (pMeta->partCode < 0 || pMeta->partCode > 365 * 10000) {
        delete pTmpBuf;
        return XTSDB_FILE_CHECK_FAILED;
    }

    m_bgDayTs = MillisPerDay * pMeta->partCode;
    m_edDayTs = m_bgDayTs + MillisPerDay;

    //2. 读取数据内容
    size_t readPos = 0;
    const char *pTmpItem = pTmpBuf;
    MemPageIdx memPageIdx;
    while (true) {
        pTmpItem += sizeof(NormalIdxItem);
        if (pTmpItem >= (pTmpBuf + NORMALIDX_FILE_BLOCK_SIZE)) {
            readPos += NORMALIDX_FILE_BLOCK_SIZE;
            if (readPos >= fileSize)
                break;

            retVal = m_idxFile.Read(pTmpBuf, NORMALIDX_FILE_BLOCK_SIZE, readPos);
            if (retVal != XTSDB_ERROR_NONE) {
                delete pTmpBuf;
                return retVal;
            }
            pTmpItem = pTmpBuf;
        }

        const NormalIdxItem *pIdxItem = (const NormalIdxItem *) pTmpItem;
        if (pIdxItem->crc_ == 0 && pIdxItem->spotId > 0) {
            if (pIdxItem->idxTs < m_bgDayTs || pIdxItem->idxTs >= m_edDayTs) {
                delete pTmpBuf;
                return XTSDB_OPEN_FAIL;
            }

            vector<MemPageIdx> *pIdxVec = nullptr;
            auto idxIt = m_idxMap.find(pIdxItem->spotId);
            if (idxIt == m_idxMap.end()) {
                pIdxVec = new vector<MemPageIdx>();
                pIdxVec->reserve(2);
                m_idxMap.insert(pair < int64_t, vector< MemPageIdx > * > (pIdxItem->spotId, pIdxVec));
            } else {
                pIdxVec = idxIt->second;
            }

            memPageIdx.pageNo = pIdxItem->pageNo;
            memPageIdx.tstamp = static_cast<uint32_t>(pIdxItem->idxTs - m_bgDayTs);
            if (pIdxVec->empty() || pIdxVec->back().tstamp < memPageIdx.tstamp) {
                pIdxVec->push_back(memPageIdx);
            } else {
                pIdxVec->push_back(memPageIdx);
                std::sort(pIdxVec->begin(), pIdxVec->end(), MemPageIdxSortComp);
            }

            m_curPos += sizeof(NormalIdxItem);

            if (pIdxItem->pageNo > m_maxPageNo)
                m_maxPageNo = pIdxItem->pageNo;
        } else {
            break;
        }
    }
    delete pTmpBuf;
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB NormalPartIdx::Close() {
    std::unique_lock<mutex> idxLock(m_idxMutex);
    std::unique_lock<mutex> fileLock(m_fileMutex);
    m_idxFile.Close();
    m_curPos = 0;
    for (auto devIt = m_idxMap.begin(); devIt != m_idxMap.end(); devIt++) {
        delete devIt->second;
    }
    m_idxMap.clear();

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB NormalPartIdx::AddIdx(int64_t spotId, int64_t idxTs, int32_t pageNo) {
    if (spotId <= 0 || idxTs < m_bgDayTs || idxTs >= m_edDayTs || pageNo <= 0)
        return XTSDB_ERROR_PARAM;

    MemPageIdx pageIdx;
    pageIdx.tstamp = static_cast<uint32_t>(idxTs - m_bgDayTs);
    pageIdx.pageNo = pageNo;

    std::unique_lock<mutex> idxLock(m_idxMutex);
    vector<MemPageIdx> *pIdxVec = nullptr;
    auto idxIt = m_idxMap.find(spotId);
    if (idxIt == m_idxMap.end()) {
        pIdxVec = new vector<MemPageIdx>();
        pIdxVec->reserve(2);
        m_idxMap.insert(pair < int64_t, vector< MemPageIdx > * > (spotId, pIdxVec));
    } else {
        pIdxVec = idxIt->second;
    }

    if (pIdxVec->empty() || pIdxVec->back().tstamp < pageIdx.tstamp) {
        pIdxVec->push_back(pageIdx);
    } else {
        pIdxVec->push_back(pageIdx);
        std::sort(pIdxVec->begin(), pIdxVec->end(), MemPageIdxSortComp);
    }

    if (pageNo > m_maxPageNo) {
        m_maxPageNo = pageNo;
    }
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB NormalPartIdx::WriteIdx(const vector<NormalPageIdx> &idxVec) {
    if (idxVec.size() == 0)
        return XTSDB_ERROR_NONE;

    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    std::unique_lock<mutex> fileLock(m_fileMutex);

    size_t idxBufLen = idxVec.size() * sizeof(NormalIdxItem);
    char *pTmpBuf = new(std::nothrow)char[idxBufLen];
    if (pTmpBuf == nullptr)
        return XTSDB_WRITE_FAIL;

    memset(pTmpBuf, 0, idxBufLen);
    unsigned char *pTmpItem = (unsigned char *) pTmpBuf;
    for (auto idxIt = idxVec.begin(); idxIt != idxVec.end(); idxIt++) {
        NormalIdxItem *pItem = (NormalIdxItem *) pTmpItem;
        pItem->spotId = idxIt->spotId;
        pItem->pageNo = idxIt->pageNo;
        pItem->idxTs = idxIt->idxTs;
        pItem->crc_ = 0;//StringTool::CRC32(pTmpItem, (sizeof(NormalIdxItem) - 4));
        pTmpItem += sizeof(NormalIdxItem);
    }

    size_t idxFileSize = m_idxFile.FileSize();
    if ((m_curPos + idxBufLen) >= idxFileSize) {
        retVal = m_idxFile.Grow(NORMALIDX_FILE_BLOCK_SIZE);
        if (retVal != XTSDB_ERROR_NONE) {
            delete pTmpBuf;
            return retVal;
        }

    }
    retVal = m_idxFile.Write(pTmpBuf, idxBufLen, m_curPos);
    if (retVal != XTSDB_ERROR_NONE) {
        delete pTmpBuf;
        return retVal;
    }

    m_idxFile.Sync();
    m_curPos += idxBufLen;
    delete pTmpBuf;
    return retVal;
}

E_ERROR_XTSDB NormalPartIdx::GetIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx) {
    if (pIdx == nullptr)
        return XTSDB_ERROR_PARAM;

    uint32_t partTs = 0;
    if (ts >= m_edDayTs) {
        partTs = static_cast<uint32_t>(MillisPerDay - 1);
    } else if (ts >= m_bgDayTs) {
        partTs = static_cast<uint32_t>(ts - m_bgDayTs);
    }

    std::unique_lock<mutex> idxLock(m_idxMutex);
    auto spotIt = m_idxMap.find(spotId);
    if (spotIt != m_idxMap.end()) {
        if (spotIt->second->empty())
            return XTSDB_IDX_NOT_FOUND;

        vector<MemPageIdx> *pIdxVec = spotIt->second;
        size_t pos = PageIdxBinarySearch(pIdxVec, partTs);
        pIdx->spotId = spotId;
        pIdx->pageNo = (*pIdxVec)[pos].pageNo;
        pIdx->idxTs = m_bgDayTs + (*pIdxVec)[pos].tstamp;
        return XTSDB_ERROR_NONE;
    }

    return XTSDB_SPOT_NOT_FOUND;
}

E_ERROR_XTSDB NormalPartIdx::GetPrevIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx) {
    if (pIdx == nullptr)
        return XTSDB_ERROR_PARAM;

    uint32_t partTs = 0;
    if (ts >= m_edDayTs)
        partTs = static_cast<uint32_t>(MillisPerDay - 1);
    else if (ts >= m_bgDayTs)
        partTs = static_cast<uint32_t>(ts - m_bgDayTs);

    std::unique_lock<mutex> idxLock(m_idxMutex);
    auto devIt = m_idxMap.find(spotId);
    if (devIt != m_idxMap.end()) {
        if (devIt->second->empty())
            return XTSDB_IDX_NOT_FOUND;

        vector<MemPageIdx> *pIdxVec = devIt->second;
        size_t pos = PageIdxBinarySearch(pIdxVec, partTs);
        if (pos > 0) {
            pIdx->spotId = spotId;
            pIdx->pageNo = (*pIdxVec)[pos - 1].pageNo;
            pIdx->idxTs = m_bgDayTs + (*pIdxVec)[pos - 1].tstamp;
            return XTSDB_ERROR_NONE;
        }

        return XTSDB_IDX_NOT_FOUND;
    }

    return XTSDB_SPOT_NOT_FOUND;
}

E_ERROR_XTSDB NormalPartIdx::GetNextIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx) {
    if (pIdx == nullptr)
        return XTSDB_ERROR_PARAM;

    uint32_t partTs = static_cast<uint32_t>(ts - m_bgDayTs);

    std::unique_lock<mutex> idxLock(m_idxMutex);
    auto devIt = m_idxMap.find(spotId);
    if (devIt != m_idxMap.end()) {
        if (devIt->second->empty())
            return XTSDB_IDX_NOT_FOUND;

        vector<MemPageIdx> *pIdxVec = devIt->second;
        size_t pos = PageIdxBinarySearch(pIdxVec, partTs);
        if ((pos + 1) < pIdxVec->size()) {
            pIdx->spotId = spotId;
            pIdx->pageNo = (*pIdxVec)[pos + 1].pageNo;
            pIdx->idxTs = m_bgDayTs + (*pIdxVec)[pos + 1].tstamp;
            return XTSDB_ERROR_NONE;
        }
        return XTSDB_IDX_NOT_FOUND;
    }

    return XTSDB_SPOT_NOT_FOUND;
}

void NormalPartIdx::GetAllSpotId(vector<int64_t> &spotIdVec) {
    spotIdVec.resize(m_idxMap.size());
    size_t pos = 0;
    for (auto idxIt = m_idxMap.begin(); idxIt != m_idxMap.end(); idxIt++) {
        spotIdVec[pos++] = idxIt->first;
    }

    std::sort(spotIdVec.begin(), spotIdVec.end());
}
