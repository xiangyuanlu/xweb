#pragma once

#include "xtsdb_define.h"
#include "data_define.h"

typedef struct _NormalDataHead {
    uint32_t pageCrc_;      //页的校验码
    int32_t pageNo_;       //页号
    int32_t spotId_;        //设备ID
    int32_t recCnt_;       //当前存储的记录条数
    int64_t idxTs_;        //索引时间戳
    uint64_t pageSize_;    //页大小
    int32_t freeBytes_;    //空闲字节数
    char padding_[12];     //
} NormalDataHead;


class NormalDataPage {
public:
    NormalDataPage();

    ~NormalDataPage();

    E_ERROR_XTSDB Load(uint8_t *pPage);

    void Init(uint8_t *pPage, int32_t pageNo, int64_t spotId, int64_t idxTs);

    int32_t GetPageNo() const;

    int64_t GetSpotId() const;

    uint16_t GetRecCnt() const;

    uint16_t GetFreeBytes() const;

    int64_t GetIdxTs() const;

    int64_t GetPageSize() const;

    E_ERROR_XTSDB InsertData(const TDataUnit *data);

    E_ERROR_XTSDB GetRecDataByTs(string spotId, int64_t bgTs, int64_t edTs, vector<TDataUnit> &dataVct);

    E_ERROR_XTSDB GetRecTstamp(size_t idx, int64_t *pTstamp);

private:
    uint8_t *pPage_;
};

