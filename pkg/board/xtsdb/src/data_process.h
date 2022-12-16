#pragma once

#include "xtsdb_define.h"
#include "data_define.h"
#include "os_file.h"
#include "mem_map_file.h"

using namespace std;

class TsdbDataProcess {
public:
    static TsdbDataProcess *Instance() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        std::unique_lock<std::mutex> lock(tsdb_mutex);
        if (m_pInst == nullptr) {
            m_pInst = new TsdbDataProcess();
        }
        return m_pInst;
    }

    bool InsertData(const std::list<TDataUnit> &datas);

    bool SearchRecData(const TWebParam *webParam, std::map<std::string,std::vector<TDataUnit>> &datas);

private:
    TsdbDataProcess();
    ~TsdbDataProcess();
    static TsdbDataProcess *m_pInst;
    static mutex tsdb_mutex;

    void Open(const string &timestamp = "");

    void compressData(int max_value_cnt);
    void compressTask();
    void getFileList(const TWebParam *param, vector<string> &file_paths);
    void deleteFilesOutdate();
   // bool SearchRecDataFromMap(int spot_id, int start_time, int end_time, vector<TDataUnit> &datas);

private:
    mutex m_fileMutex;
    mutex m_mutex;

    map<int, list<TDataUnit>> m_mapIdToDatas;
    list<TDataUnit> m_listData;
    string m_dirBase;
    string m_dirBaseCompress;
    int m_iTimeInterval;
    int m_maxRamSize;
    int m_maxRamTime;

    bool m_Running;
    int m_iMaxRamCnt;

    char *normal_buf;
    int normal_buf_size;

    char *comp_buf;
    int comp_buf_size;
};

