//
// Created by wuzhixi on 2020/5/19.
//
#pragma once

#include "xtsdb_define.h"
#include "data_define.h"

using namespace std;

class CompDataPart {
public:
    static CompDataPart *Instance() {
        if (m_pCompPart != nullptr) {
            return m_pCompPart;
        }
        m_pCompPart = new CompDataPart();
        return m_pCompPart;
    }

    //查询数据
    E_ERROR_XTSDB SearchRecData(const TWebParam *webParam, vector<TDataUnit> &dataVct);

    void ThreadPause();

    void ThreadRestart();

    void CompFileTask();

private:
    CompDataPart();

    ~CompDataPart();

    void GetCompFileTsList(vector<int64_t> &fileTsVec);

    E_ERROR_XTSDB GetRecDataBySpotId(int spotId, vector<TDataUnit> &dataVct);

    void CompNormalFile();

private:
    bool m_Running;
    bool m_PauseFlag;
    static CompDataPart *m_pCompPart;
    string m_dataPath;
    mutex m_mt;
    unsigned int m_pageSize;
};
