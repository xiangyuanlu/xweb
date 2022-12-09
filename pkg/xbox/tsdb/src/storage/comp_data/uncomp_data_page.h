//
// Created by wuzhixi on 2020/5/19.
//
#pragma once

#include "xtsdb_define.h"
#include "data_define.h"
#include "mem_map_file.h"

using namespace std;

class UnCompDataPart {
public:
    UnCompDataPart();

    ~UnCompDataPart();
    //查询数据

    E_ERROR_XTSDB InitDataFile(string dataPath);

    E_ERROR_XTSDB GetRecord(string spotId, uint64_t bgTs, uint64_t edTs, vector<TDataUnit> &dataVct);

private:
    E_ERROR_XTSDB GetIdx(int64_t spotId, int64_t ts, CompSpotId *pCompSpotId, int *pCurIdx);

    E_ERROR_XTSDB LoadCompPage(const uint8_t *pBuf, size_t bufLen);

private:
    MemMapFile dataMemMap_;
    const uint8_t *pData_;
    uint8_t *pRawBuf_;
    const CompSpotId *pSpotId_;
    int32_t spotCnt_;
    int64_t bgDayTs_;
    int64_t edDayTs_;
    int64_t pageSize_;
};
