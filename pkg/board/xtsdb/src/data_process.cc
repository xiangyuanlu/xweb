#include <thread>
#include <unistd.h>
#include <new>

#include "zstd/lib/zstd.h"
#include "time_util.h"
#include "common/log.h"
#include "shell_util.h"
#include "string_util.h"

#include "config_param.h"
#include "spot_manager.h"
#include "data_process.h"


using namespace xbrother;
TsdbDataProcess *TsdbDataProcess::m_pInst = nullptr;
std::mutex TsdbDataProcess::tsdb_mutex;

TsdbDataProcess::TsdbDataProcess() {
    //获取配置
    TConfigParam param;
    ConfigManager::Instance()->GetConfig(param);
    //获取数据存储文件路径
    string m_dirBase = StringEndWith(param.sPersistenceDir, "/") ? param.sPersistenceDir : (param.sPersistenceDir + "/");
    if (!CanAccess(m_dirBase)) {
        mkdir(m_dirBase);
    }

    m_dirBaseCompress = m_dirBase + "compress/";
    if (!CanAccess(m_dirBaseCompress)) {
        mkdir(m_dirBaseCompress);
    }

    normal_buf = nullptr;
    normal_buf_size = 0;

    comp_buf = nullptr;
    comp_buf_size = 0;

    //创建缓存处理线程，定时将缓存数据刷入页信息中
    m_Running = true;
    m_iMaxRamCnt = 0;

    std::thread taskThread(&TsdbDataProcess::compressTask, this);
    taskThread.detach();
}

TsdbDataProcess::~TsdbDataProcess() {
    m_Running = false;
    if (comp_buf != nullptr) {
        delete[]comp_buf;
    }
    if (normal_buf != nullptr) {
        delete[]normal_buf;
    }
}

bool TsdbDataProcess::InsertData(const std::list<TDataUnit> &datas) {

    SpotManager *spotManager = SpotManager::Instance();
    m_mutex.lock();
    for (auto &data : datas) {
        int spot_id = spotManager->FindIdBySpotId(data.sPointId);//获取对应的int id
        if (spot_id < 0) {
            spot_id = spotManager->AddSpotId(data.sPointId);
        }

        m_mapIdToDatas[spot_id].push_back(data);
        int size = m_mapIdToDatas[spot_id].size();
        m_iMaxRamCnt = (m_iMaxRamCnt >= size) ? m_iMaxRamCnt : size;
    }
    m_mutex.unlock();
    return true;
}

void TsdbDataProcess::compressTask() {
    Debugf("compressTask start");
    //ExecCmdWithoutResult("ulimit -s 1024");
    while (m_Running) {
        if (!ConfigManager::Instance()->IsStorageEnabled()) {
            msleep(60000);
            continue;
        }
        msleep(30000);
        int maxSpotMemoryCount = ConfigManager::Instance()->GetMaxSpotMemoryCount();//预防保存数据期间配置被修改
        if (m_iMaxRamCnt >= maxSpotMemoryCount) {
            compressData(maxSpotMemoryCount);
            m_mutex.lock();
            m_iMaxRamCnt -= maxSpotMemoryCount;//当有较多数据时，分长时间写入
            m_mutex.unlock();
        }
        deleteFilesOutdate();
    }
}

void TsdbDataProcess::compressData(int max_value_cnt) {
    Errorf("compressData start");
    SpotManager *spotMgr = SpotManager::Instance();
    int spot_count = spotMgr->GetIdCount();
    int rec_len = sizeof(float) + sizeof(unsigned short);
    size_t file_size = spot_count * (sizeof(THeadSpot) + rec_len * max_value_cnt);

    if (normal_buf_size < file_size) {
        if (normal_buf != nullptr) {
            delete []normal_buf;
            normal_buf = nullptr;
        }
        normal_buf = new(nothrow)char[file_size];
        if (normal_buf == nullptr) {
            Errorf("compressData new buf error size:%d", file_size);
            return;
        }
        normal_buf_size = file_size;
    }

    memset(normal_buf, 0, normal_buf_size);
    //file head
    THeadFile head_file;
    head_file.spot_cnt = spot_count;
    head_file.spot_value_cnt = max_value_cnt;
    head_file.start_time = 0;
    head_file.end_time = 0;
    int offset = 0;
    //file content
    uint32_t spot_idx = 1;
    while (spot_idx <= spot_count) {
        m_mutex.lock();
        list <TDataUnit> datas;
        int datasSize = 0;
        int date_code = 0;
        while (!m_mapIdToDatas[spot_idx].empty()) {
            int code = m_mapIdToDatas[spot_idx].front().iTstamp/SecondsPerDay;
            if (date_code == 0) {
                date_code = code;
            }
            if (date_code != code) {
                break;
            }

            datas.splice(datas.end(), m_mapIdToDatas[spot_idx], m_mapIdToDatas[spot_idx].begin());
            datasSize++;
            if (datasSize == max_value_cnt) {
                break;
            }
        }
        m_mutex.unlock();

        THeadSpot head_spot;
        head_spot.id = spot_idx;
        head_spot.rec_cnt = datas.size();
        head_spot.ts = datas.front().iTstamp;
        memcpy(normal_buf + offset, &(head_spot), sizeof(THeadSpot));
        offset += sizeof(THeadSpot);
        ++spot_idx;

        for (TDataUnit &data : datas) {
            if (data.iTstamp == 0 || data.sPointId == "") {
                continue;//异常值不做存储
            }
            if (head_file.start_time == 0) {
                head_file.start_time = data.iTstamp;
                head_file.end_time = data.iTstamp;
            } else {
                head_file.start_time = head_file.start_time > data.iTstamp ? data.iTstamp : head_file.start_time;
                head_file.end_time = head_file.end_time > data.iTstamp ? head_file.end_time : data.iTstamp;
            }

            unsigned short ts = (unsigned short) (data.iTstamp - head_spot.ts);
            memcpy(normal_buf + offset, &ts, sizeof(unsigned short));
            offset += sizeof(unsigned short);
            memcpy(normal_buf + offset, &(data.val_), sizeof(float));
            offset += sizeof(float);
        }
        //补缺
        if (datasSize < max_value_cnt) {
            offset += (max_value_cnt - datasSize) * rec_len;
        }
    }
    ZSTD_compressBound(file_size);
    int temp_size = sizeof(THeadFile) + file_size / 2;
    if (comp_buf_size < temp_size) {
        if (comp_buf != nullptr) {
            delete[]comp_buf;
            comp_buf = nullptr;
        }
        try {
            comp_buf = new char[temp_size];
        } catch (...) {
            Errorf("compress_buf new fail");
            return;
        }
        comp_buf_size = temp_size;
    }
    memset(comp_buf, 0, comp_buf_size);
    size_t compressed_len = ZSTD_compress((void *) (comp_buf + sizeof(THeadFile)), comp_buf_size - sizeof(THeadFile), (void *) normal_buf, file_size, 1);
    if (ZSTD_isError(compressed_len)) {
        Errorf("ZSTD_compress error, abort");
        return;
    }
    head_file.data_len = compressed_len;
    memcpy(comp_buf, &(head_file), sizeof(THeadFile));
    if (!CanAccess(m_dirBaseCompress)) {
        mkdir(m_dirBaseCompress);
    }
    int date_code = head_file.start_time / SecondsPerDay;
    string compress_filename = m_dirBaseCompress + COMP_DATA_FILE + to_string(date_code);
    OSFile compress_file;
    if (!CanAccess(compress_filename)) {
        compress_file.OpenNew(compress_filename.c_str());
        compress_file.Write(comp_buf, compressed_len + sizeof(THeadFile));
    } else {
        compress_file.OpenAdd( compress_filename.c_str());
        compress_file.Write(comp_buf, compressed_len + sizeof(THeadFile));
    }
    compress_file.Sync();
    compress_file.Close();
    Errorf("compressData end");
}

bool TsdbDataProcess::SearchRecData(const TWebParam *param, std::map<std::string, std::vector<TDataUnit>> &datas) {
    Debugf("SearchRecData start");
    map<int, string> spotMap;
    for (auto &spot_str : param->spotIdList) {
        int spot_id = SpotManager::Instance()->FindIdBySpotId(spot_str);
        if (spot_id > 0) {
            spotMap[spot_id] = spot_str;
        }
        std::vector<TDataUnit> vct;
        datas[spot_str] = vct;
    }

    if (spotMap.size() == 0) {
        Debugf("SearchRecData fail, cannot find");
        return false;
    }
    int rec_len = sizeof(float) + sizeof(unsigned short);
    char *buf_decompress = nullptr;
    int bufsize_decompress = 0;
    vector <string> file_paths;
    getFileList(param, file_paths);
    if (file_paths.size() == 0) {
        Debugf("cannot found any compress file");
        m_mutex.lock();
        for (auto &iterMap : spotMap) {
            if (m_mapIdToDatas[iterMap.first].size() == 0) {
                continue;
            }
            for (TDataUnit &iter : m_mapIdToDatas[iterMap.first]) {
                if (iter.iTstamp >= param->iTsStart && iter.iTstamp <= param->iTsEnd) {
                    datas[iterMap.second].push_back(iter);
                }
            }
        }
        m_mutex.unlock();
        return true;
    }
    for (string &filepath : file_paths) {
        MemMapFile compress_file;
        if (!compress_file.Open(filepath.c_str(), false)) {
            Errorf("compress_file open error. %s", filepath.c_str());
            continue;
        }
        int file_size = compress_file.FileSize();
        if (file_size <= sizeof(THeadFile)) {
            Errorf("compress_file file_size error. %d", file_size);
            continue;
        }
        uint8_t *pFileBase = compress_file.GetBaseAddr();
        if (pFileBase == nullptr) {
            Errorf("compress_file GetBaseAddr error. %s", filepath.c_str());
            continue;
        }
        int file_offset = 0;
        while (true) {
            if (file_offset >= file_size) {
                break;
            }
            THeadFile head_file;
            memcpy((void*)&head_file, pFileBase + file_offset, sizeof(THeadFile));
            if (head_file.start_time > param->iTsEnd || head_file.end_time < param->iTsStart) {
                file_offset += sizeof(THeadFile) + head_file.data_len;
                continue;
            }
            file_offset += sizeof(THeadFile);
            int data_len = head_file.data_len;
            void* comp_data = (void *)(pFileBase + file_offset);
            //解压
            size_t decompress_size_needed = ZSTD_getDecompressedSize(comp_data, data_len);
            if (bufsize_decompress < decompress_size_needed) {
                if (buf_decompress != nullptr) {
                    delete[] buf_decompress;
                    buf_decompress = nullptr;
                }
                try {
                    buf_decompress = new char[decompress_size_needed];
                    bufsize_decompress = decompress_size_needed;
                } catch (...) {
                    Errorf("SearchRecData buf_decompress new fail");
                    return false;
                }
            }
            file_offset += head_file.data_len;
            memset(buf_decompress, 0, bufsize_decompress);
            size_t dstSize = ZSTD_decompress((void *) buf_decompress, decompress_size_needed, comp_data, data_len);
            if (ZSTD_isError(dstSize)) {
                Errorf("ZSTD_decompress error, aborted");
                continue;
            }
            //解析
            int spot_data_len = sizeof(THeadSpot) + rec_len * head_file.spot_value_cnt;
            for (auto &iterMap : spotMap) {
                int spot_id = iterMap.first;
                if (spot_id > head_file.spot_cnt) {
                    Errorf("spot_id error");
                    continue;
                }

                size_t offset = (spot_id - 1) * spot_data_len;
                THeadSpot head_spot;
                memcpy((void *)&head_spot,buf_decompress + offset, sizeof(THeadSpot));
                if (head_spot.rec_cnt == 0 || head_spot.rec_cnt > 1000) {
                    Errorf("SearchRecData rec_cnt error:%d", head_spot.rec_cnt);
                    continue;
                }
                if (head_spot.id != spot_id) {
                    Errorf("SearchRecData id error:%d", head_spot.id);
                    continue;
                }
                offset += sizeof(THeadSpot);
                for (int i = 0; i < head_spot.rec_cnt; i++) {
                    TDataUnit data;
                    data.sPointId = iterMap.second;
                    unsigned short ts = 0;
                    memcpy(&ts, buf_decompress + offset, sizeof(unsigned short));
                    data.iTstamp = head_spot.ts + ts;
                    offset += sizeof(unsigned short);
                    memcpy(&data.val_, buf_decompress + offset, sizeof(float));
                    offset += sizeof(float);

                    if (data.iTstamp >= param->iTsStart && data.iTstamp <= param->iTsEnd) {
                        datas[iterMap.second].push_back(data);
                    }
                }
            }
        }
    }
    if (buf_decompress != nullptr) {
        delete[] buf_decompress;
    }
    m_mutex.lock();
    for (auto &iterMap : spotMap) {
        if (m_mapIdToDatas[iterMap.first].size() == 0) {
            continue;
        }
        for (TDataUnit &iter : m_mapIdToDatas[iterMap.first]) {
            if (iter.iTstamp >= param->iTsStart && iter.iTstamp <= param->iTsEnd) {
                datas[iterMap.second].push_back(iter);
            }
        }
    }
    m_mutex.unlock();

    Debugf("SearchRecData end");
    return true;
}

void TsdbDataProcess::getFileList(const TWebParam *param, vector <string> &file_paths) {
    int start_date = param->iTsStart / SecondsPerDay;
    int end_date = param->iTsEnd / SecondsPerDay;

    vector <string> sub_dirs;
    string temp_dir = StripRight(m_dirBaseCompress, "/");
    ScanDir(temp_dir.c_str(), sub_dirs);
    for (string &sub_dir : sub_dirs) {
        int sp = sub_dir.rfind("_");
        string temp = sub_dir.substr(sp + 1, sub_dir.size() - sp - 1);

        int date = DecStringToInt(temp);
        if (date < start_date || date > end_date) {
            continue;
        }
        file_paths.push_back(sub_dir);
    }
}


void TsdbDataProcess::deleteFilesOutdate() {
    Debugf("deleteFilesOutdate start");
    uint32_t curDay = static_cast<int32_t>(GetSystemTimeCount() / MillisPerDay);
    int max_time = ConfigManager::Instance()->GetPersistenceTime();

    vector <string> sub_dirs;
    string base_dir = StringEndWith(m_dirBaseCompress, "/") ? (m_dirBaseCompress) : (m_dirBaseCompress + "/");
    ScanDir(base_dir.c_str(), sub_dirs);
    for (string &sub_dir : sub_dirs) {
        int sp = sub_dir.rfind("_");
        string temp = sub_dir.substr(sp + 1, sub_dir.size() - sp - 1);
        int dateCode = DecStringToInt(temp);
        if (curDay < dateCode || curDay - dateCode > max_time) {
            ExecCmdWithoutResult("rm -rf " + sub_dir);
            Errorf("deleteFilesOutdate remove curDay:%d dateCode:%d %s", curDay, dateCode, sub_dir.c_str());
        }
    }
    Debugf("deleteFilesOutdate end");
}