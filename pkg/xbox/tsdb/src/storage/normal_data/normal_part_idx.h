#pragma once

#include <unordered_map>
#include "xtsdb_define.h"
#include "data_define.h"
#include "os_file.h"

typedef struct _MemPageIdx {
    uint32_t tstamp;
    int32_t pageNo;
} MemPageIdx;

typedef struct _NormalPageIdx {
    int64_t spotId;
    int64_t idxTs;
    int32_t pageNo;
    char pad4[4];
} NormalPageIdx;

class NormalPartIdx {
public:
    NormalPartIdx();

    ~NormalPartIdx();

    static E_ERROR_XTSDB Create(const char *pPath, uint32_t partCode);

    E_ERROR_XTSDB Open(const char *pPath, bool readOnly);

    E_ERROR_XTSDB Close();

    E_ERROR_XTSDB AddIdx(int64_t spotId, int64_t idxTs, int32_t pageNo);

    E_ERROR_XTSDB WriteIdx(const vector<NormalPageIdx> &idxVec);

    E_ERROR_XTSDB GetIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx);

    E_ERROR_XTSDB GetPrevIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx);

    E_ERROR_XTSDB GetNextIndex(int64_t spotId, int64_t ts, NormalPageIdx *pIdx);

    uint32_t GetPartCode() const { return static_cast<uint32_t>(m_bgDayTs / MillisPerDay); }

    int32_t GetMaxPageNo() const { return m_maxPageNo; }

    void GetAllSpotId(vector<int64_t> &spotIdVec);

private:
    OSFile m_idxFile;
    string m_idxPath;
    size_t m_curPos;        //下一个写入的索引文件位置
    int64_t m_bgDayTs;
    int64_t m_edDayTs;

    bool m_readOnly;
    int32_t m_maxPageNo;     //当前最大使用的数据页

    mutex m_idxMutex;
    mutex m_fileMutex;
    unordered_map<int64_t, vector<MemPageIdx>*> m_idxMap;
};
