#pragma once

#include "xtsdb_define.h"
#include "data_define.h"
#include "os_file.h"
#include "normal_part_idx.h"


typedef struct _PageInfo {
    int32_t recCnt_;       //当前存储的记录条数
    int64_t idxTs_;        //索引时间戳
    int32_t freeBytes_;    //空闲字节数
} PageInfo;

using namespace std;

class NormalDataPart {
public:
    static NormalDataPart *Instance() {
        if (m_pNormalPart != nullptr) {
            return m_pNormalPart;
        }
        m_pNormalPart = new NormalDataPart();
        return m_pNormalPart;
    }

    //插入数据
    E_ERROR_XTSDB InsertData(const list<TDataUnit> &dataList, list<int> &errList);

    //查询数据
    E_ERROR_XTSDB SearchRecData(const TWebParam *webParam, vector<TDataUnit> &dataVct);
    //设置缓存空间
    //设置页大小
private:
    NormalDataPart();
    ~NormalDataPart();
    static NormalDataPart *m_pNormalPart;

private:
    void OpenOrCreateFile(string dayCode = "");

    void WriteDataToFile();

    void ExecInsertTask();

private:
    NormalPartIdx m_partIdx;
    list<TDataUnit> m_dataList;
    string m_dataPath;
    uint32_t m_pageSize;
    uint32_t m_maxRamTime;
    uint32_t m_maxRamSize;
    OSFile m_normalFile;
    bool m_Running;
    mutex m_mutex;
    mutex m_fileMutex;
    map<int32_t, PageInfo> m_pageInfo;//pageNo:dataRct
};

