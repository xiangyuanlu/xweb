#include "common/file.h"
#include "comp_part_builder.h"
#include "comp_data_part.h"
#include "zstd.h"
#include "normal_data_page.h"

CompPartBuilder::CompPartBuilder() {
    dataOffset_ = 0;
    dayBgTs_ = 0;
    pCompBuf_ = nullptr;
    rawLen_ = 0;
}

CompPartBuilder::~CompPartBuilder() {
    if (pCompBuf_ != nullptr) {
        free(pCompBuf_);
        pCompBuf_ = nullptr;
    }
}

E_ERROR_XTSDB CompPartBuilder::Create(uint32_t partCode, uint32_t pageSize, const char *pDataPath) {
    dayBgTs_ = MillisPerDay * partCode;
    dataPath_ = pDataPath;
    dataPath_ += COMP_DATA_FILE + to_string(partCode) + ".dat";
    tmpDataPath_ = pDataPath + to_string(partCode) + ".tmp";
    spotIdxList_.clear();

    if (File::Exist(tmpDataPath_)) {
        File::Delete(tmpDataPath_);
    }

    E_ERROR_XTSDB retVal = dataFile_.OpenNew(tmpDataPath_.c_str());
    if (retVal != XTSDB_ERROR_NONE) {
        return retVal;
    }

    DataFileMeta fileMeta;
    memset(&fileMeta, 0, sizeof(DataFileMeta));
    strncpy(fileMeta.fileTitle, COMPRESSDATA_FILE_TYPE_STR, sizeof(fileMeta.fileTitle));
    fileMeta.dateCode = partCode;
    fileMeta.pageSize = pageSize;
    fileMeta.fileType = 1;

    retVal = dataFile_.Write(&fileMeta, sizeof(DataFileMeta), 0);
    if (retVal != XTSDB_ERROR_NONE) {
        return retVal;
    }
    dataFile_.Sync();
    dataOffset_ = sizeof(DataFileMeta);
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB CompPartBuilder::Append(uint8_t *pPage) {
    if (!dataFile_.IsOpen()) {
        return XTSDB_OPEN_FAIL;
    }

    size_t recCnt = 0;
    int64_t bgTs = 0;
    int64_t edTs = 0;
    int64_t spotId = 0;

    //导入每一个页数据并解析，将spotId解析出来并生成对应索引信息
    NormalDataPage dataPage;
    dataPage.Load(pPage);
    spotId = dataPage.GetSpotId();
    recCnt = dataPage.GetRecCnt();
    bgTs = dataPage.GetIdxTs();
    dataPage.GetRecTstamp(recCnt - 1, &edTs);
    size_t rawLen = dataPage.GetPageSize() + sizeof(CompBlockHead);
    do {
        if (rawLen_ >= rawLen) {
            break;
        }
        if (pCompBuf_ != nullptr) {
            free(pCompBuf_);
            pCompBuf_ = nullptr;
        }
        pCompBuf_ = (uint8_t *) malloc(rawLen);
        if (pCompBuf_ == nullptr) {
            return XTSDB_IOERR;
        }
        rawLen_ = rawLen;
    } while (false);

    memset(pCompBuf_, 0, rawLen_);

    int dataLen = dataPage.GetPageSize() - dataPage.GetFreeBytes();
    size_t dstSize = ZSTD_compressBound(dataLen);
    int compLen = ZSTD_compress((void *) (pCompBuf_ + sizeof(CompBlockHead)), dstSize, (void *) (pPage), dataLen, 1);
    if (ZSTD_isError(compLen)) {
        return XTSDB_COMPRESS_ERROR;
    }

    CompBlkIdx blkIdx;
    CompBlockHead *pCompHead = (CompBlockHead *) pCompBuf_;
    pCompHead->magic_ = HIS_BLOCK_DATA_MAGIC;
    pCompHead->dataLen_ = static_cast<uint32_t>(compLen);

    E_ERROR_XTSDB retVal = dataFile_.Write(pCompBuf_, (compLen + sizeof(CompBlockHead)), dataOffset_);
    if (retVal != XTSDB_ERROR_NONE)
        return retVal;

    if (spotIdxList_.size() == 0 || spotIdxList_.back().first != spotId) {
        SpotIdxType spotIdPair(spotId, vector<CompBlkIdx>());
        spotIdxList_.push_back(spotIdPair);
    }

    blkIdx.blkPos_ = dataOffset_;
    blkIdx.blkLen_ = static_cast<int32_t>(compLen + sizeof(CompBlockHead));
    blkIdx.bgTsForDay_ = static_cast<int32_t>(bgTs - dayBgTs_);
    spotIdxList_.back().second.push_back(blkIdx);

    dataOffset_ += (compLen + sizeof(CompBlockHead));

    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB CompPartBuilder::Finish() {
    E_ERROR_XTSDB retVal = WriteIdxBlk();

    dataFile_.Sync();
    dataFile_.Close();

    if (retVal != XTSDB_ERROR_NONE)
        File::Delete(tmpDataPath_);
    else
        File::Rename(tmpDataPath_, dataPath_);

    return retVal;
}

E_ERROR_XTSDB CompPartBuilder::Abandon() {
    dataFile_.Close();
    File::Delete(tmpDataPath_);
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB CompPartBuilder::WriteIdxBlk() {
    if (dataOffset_ == sizeof(DataFileMeta)) {
        return XTSDB_NODATA;
    }
    E_ERROR_XTSDB retVal = XTSDB_ERROR_NONE;
    const int align = PDB_KB_BYTES(4);
    size_t pos = 0;
    CompDataFooter footer;
    vector<CompSpotId> devIdxVec;
    devIdxVec.resize(spotIdxList_.size());

    memset(&footer, 0, sizeof(CompDataFooter));
    footer.blkDataLen_ = dataOffset_;

    //写入填充块
    int curMod = (dataOffset_ + sizeof(CompBlockHead)) & (align - 1);
    int slop = (curMod == 0 ? 0 : align - curMod);
    memset(pCompBuf_, 0, (slop + sizeof(CompBlockHead)));
    ((CompBlockHead *) pCompBuf_)->magic_ = HIS_BLOCK_PAD_MAGIC;
    ((CompBlockHead *) pCompBuf_)->dataLen_ = slop;
    retVal = dataFile_.Write(pCompBuf_, (slop + sizeof(CompBlockHead)), dataOffset_);
    if (retVal != XTSDB_ERROR_NONE) {
        return retVal;
    }

    dataOffset_ += (slop + sizeof(CompBlockHead));

    for (auto spotIt = spotIdxList_.begin(); spotIt != spotIdxList_.end(); spotIt++) {
        const CompBlkIdx *pBlkIdxs = spotIt->second.data();
        size_t idxDataLen = sizeof(CompBlkIdx) * spotIt->second.size();
        devIdxVec[pos].spotId_ = spotIt->first;
        devIdxVec[pos].bgPos_ = dataOffset_;
        devIdxVec[pos].blkIdxCnt_ = static_cast<int32_t>(spotIt->second.size());
        devIdxVec[pos].allBlkIdxCrc_ = 0;

        retVal = dataFile_.Write(pBlkIdxs, idxDataLen, dataOffset_);
        if (retVal != XTSDB_ERROR_NONE)
            return retVal;

        dataOffset_ += idxDataLen;
        pos++;
    }

    const CompSpotId *pDevIds = devIdxVec.data();
    size_t devDataLen = sizeof(CompSpotId) * devIdxVec.size();
    retVal = dataFile_.Write(pDevIds, devDataLen, dataOffset_);
    if (retVal != XTSDB_ERROR_NONE)
        return retVal;

    footer.devIdsPos_ = dataOffset_;
    footer.devCnt_ = devIdxVec.size();
    footer.devCrc_ = 0;

    footer.footCrc_ = 0;

    dataOffset_ += devDataLen;
    retVal = dataFile_.Write(&footer, sizeof(CompDataFooter), dataOffset_);
    if (retVal != XTSDB_ERROR_NONE)
        return retVal;

    dataOffset_ += sizeof(CompDataFooter);

    return XTSDB_ERROR_NONE;
}