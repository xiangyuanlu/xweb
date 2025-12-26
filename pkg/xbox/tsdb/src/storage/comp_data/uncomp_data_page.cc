#include "uncomp_data_page.h"
#include "zstd.h"
#include "normal_data_page.h"
#include "SpotManager.h"

UnCompDataPart::UnCompDataPart() {
    pData_ = nullptr;
    pRawBuf_ = nullptr;
}

UnCompDataPart::~UnCompDataPart() {
    if (dataMemMap_.IsOpened()) {
        dataMemMap_.Close();
    }
    if (pRawBuf_ != nullptr) {
        free(pRawBuf_);
        pRawBuf_ = nullptr;
    }
}

E_ERROR_XTSDB UnCompDataPart::GetRecord(string spotId, uint64_t bgTs, uint64_t edTs, vector<TDataUnit> &dataVct) {
    SpotManager *spotMgr = SpotManager::Instance();
    int iSpotId = spotMgr->FindIdBySpotId(spotId);
    if (iSpotId < 0) {
        return XTSDB_SPOT_NOT_FOUND;
    }

    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    CompSpotId compSpotId;
    int32_t curIdxPos = 0;
    if (pData_ == nullptr) {
        return XTSDB_READ_FAIL;
    }

    retVal = GetIdx(iSpotId, bgTs, &compSpotId, &curIdxPos);
    if (retVal == XTSDB_SPOT_NOT_FOUND) {
        return XTSDB_ERROR_NONE;
    }

    if (retVal != XTSDB_ERROR_NONE) {
        return retVal;
    }
    NormalDataPage normalPage;
    const CompBlkIdx *pBlkIdx = (const CompBlkIdx *) (pData_ + compSpotId.bgPos_);
    for (; curIdxPos < compSpotId.blkIdxCnt_; curIdxPos++) {
        retVal = LoadCompPage((pData_ + pBlkIdx[curIdxPos].blkPos_), pBlkIdx[curIdxPos].blkLen_);
        if (retVal != XTSDB_ERROR_NONE) {
            return retVal;
        }
        normalPage.Load(pRawBuf_);
        normalPage.GetRecDataByTs(spotId, bgTs, edTs, dataVct);
    }
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB UnCompDataPart::InitDataFile(string dataPath) {
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    if (pData_ == nullptr) {
        retVal = dataMemMap_.Open(dataPath.c_str(), false);
        if (retVal != XTSDB_ERROR_NONE)
            return retVal;

        const uint8_t *pTmpBase = dataMemMap_.GetBaseAddr();
        size_t dataSize = dataMemMap_.MemMapSize();
        if (dataSize < sizeof(DataFileMeta) + sizeof(CompDataFooter)) {
            return XTSDB_FILE_CHECK_FAILED;
        }

        const DataFileMeta *pMeta = (const DataFileMeta *) (pTmpBase);
        const CompDataFooter *pFooter = (const CompDataFooter *) (pTmpBase + dataSize - sizeof(CompDataFooter));
        pSpotId_ = (const CompSpotId *) (pTmpBase + pFooter->devIdsPos_);
        spotCnt_ = static_cast<int32_t>(pFooter->devCnt_);
        pData_ = pTmpBase;
        bgDayTs_ = pMeta->dateCode * MillisPerDay;
        edDayTs_ = bgDayTs_ + MillisPerDay;
        pageSize_ = pMeta->pageSize;
    }
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB UnCompDataPart::GetIdx(int64_t spotId, int64_t ts, CompSpotId *pCompSpotId, int *pCurIdx) {
    int32_t lwr = 0;
    int32_t upr = spotCnt_ - 1;
    int32_t idx = 0;
    int32_t tmpTs = 0;
    if (ts < bgDayTs_)
        tmpTs = 0;
    else if (ts >= edDayTs_)
        tmpTs = static_cast<int32_t>(MillisPerDay - 1);
    else
        tmpTs = static_cast<int32_t>(ts - bgDayTs_);

    while (lwr <= upr) {
        idx = (lwr + upr) / 2;
        if (pSpotId_[idx].spotId_ == spotId)
            break;
        else if (pSpotId_[idx].spotId_ < spotId)
            lwr = idx + 1;
        else
            upr = idx - 1;
    }

    if (pSpotId_[idx].spotId_ != spotId)
        return XTSDB_SPOT_NOT_FOUND;

    if (pCompSpotId != nullptr)
        *pCompSpotId = pSpotId_[idx];

    int32_t blkCnt = pSpotId_[idx].blkIdxCnt_;
    const CompBlkIdx *pBlkIdx = (const CompBlkIdx *) (pData_ + pSpotId_[idx].bgPos_);
    lwr = 0;
    upr = blkCnt - 1;
    idx = 0;

    while (lwr <= upr) {
        idx = (lwr + upr) / 2;
        if (pBlkIdx[idx].bgTsForDay_ > tmpTs) {
            upr = idx - 1;
        } else {
            if ((idx + 1) == blkCnt)
                break;

            if (pBlkIdx[(idx + 1)].bgTsForDay_ > tmpTs)
                break;

            lwr = idx + 1;
        }
    }

    if (pCurIdx != nullptr)
        *pCurIdx = idx;

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB UnCompDataPart::LoadCompPage(const uint8_t *pBuf, size_t bufLen) {
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    uint32_t u32 = 0;
    const CompBlockHead *pCompBlkHead = (const CompBlockHead *) pBuf;
    if (pCompBlkHead->magic_ != HIS_BLOCK_DATA_MAGIC ||
        pCompBlkHead->dataLen_ != (bufLen - sizeof(CompBlockHead))) {
        cout << "magic_:" << pCompBlkHead->magic_ << "   pCompBlkHead->dataLen_:" << pCompBlkHead->dataLen_ << endl;
        cout << "bufLen:" << bufLen << " --sizeof(CompBlockHead)" << sizeof(CompBlockHead) << "==" << bufLen - sizeof(CompBlockHead) << endl;
        cout << "LoadCompPage 1" << endl;
    }

    if (pRawBuf_ == nullptr) {
        pRawBuf_ = (uint8_t *) malloc(pageSize_);
        if (pRawBuf_ == nullptr) {
            return XTSDB_IOERR;
        }
    }
    size_t szBufSize = ZSTD_getDecompressedSize((void *) (pBuf + sizeof(CompBlockHead)), pCompBlkHead->dataLen_);
    size_t dstSize = ZSTD_decompress((void *) pRawBuf_, szBufSize, (pBuf + sizeof(CompBlockHead)), pCompBlkHead->dataLen_);
    if (ZSTD_isError(dstSize)) {
        return XTSDB_UNCOMPRESS_ERROR;
    }
    return XTSDB_ERROR_NONE;
}
