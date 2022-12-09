//
// Created by wuzhixi on 2020/5/19.
//

#pragma once

#include "xtsdb_define.h"
#include "data_define.h"
#include "os_file.h"


class CompPartBuilder {
public:
    CompPartBuilder();

    ~CompPartBuilder();

    E_ERROR_XTSDB Create(uint32_t partCode, uint32_t pageSize, const char *pDataPath);

    E_ERROR_XTSDB Append(uint8_t* pPage);

    E_ERROR_XTSDB Finish();

    E_ERROR_XTSDB Abandon();

private:
    E_ERROR_XTSDB WriteIdxBlk();

private:
    size_t dataOffset_;
    int64_t dayBgTs_;

    OSFile dataFile_;

    string tmpDataPath_;
    string dataPath_;

    uint8_t* pCompBuf_;
    size_t rawLen_;
    typedef pair<int64_t, vector<CompBlkIdx>> SpotIdxType;
    list<SpotIdxType> spotIdxList_;
};

