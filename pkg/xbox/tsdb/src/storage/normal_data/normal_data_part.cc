#include <thread>
#include <unistd.h>

#include "common/time.h"
#include "common/shell.h"
#include "common/string.h"

#include "normal_data_part.h"
#include "configParam.h"
#include "SpotManager.h"
#include "normal_data_page.h"


NormalDataPart *NormalDataPart::m_pNormalPart = nullptr;

NormalDataPart::NormalDataPart() {
    //获取配置
    TConfigParam cParam;
    ConfigManager::Instance()->GetConfig(cParam);

    //获取数据存储文件路径
    m_dataPath = String::EndWith(cParam.sPersistenceDir, "/") ? cParam.sPersistenceDir : ("/" + cParam.sPersistenceDir);
    m_pageSize = cParam.iPageSize;
    m_maxRamTime = cParam.iMaxRamTime;
    m_maxRamSize = cParam.iMaxRamSize;
    //创建缓存处理线程，定时将缓存数据刷入页信息中
    if (cParam.bStorage) {
        m_Running = true;
        std::thread taskThread(&NormalDataPart::ExecInsertTask, this);
        taskThread.detach();
    }
}

NormalDataPart::~NormalDataPart() {
    m_Running = false;
}

E_ERROR_XTSDB NormalDataPart::InsertData(const list<TDataUnit> &dataList, list<int> &errList) {
    m_mutex.lock();
    list<TDataUnit>::const_iterator iter = dataList.begin();
    for (iter; iter != dataList.end(); iter++) {
        m_dataList.push_back(*iter);
    }
    m_mutex.unlock();
    return XTSDB_ERROR_NONE;
}

void NormalDataPart::ExecInsertTask() {
    //将index文件读取回来
    int timeCount = GetSystemTimeCount();
    while (m_Running) {
        msleep(1000);
        if (GetSystemTimeCount() - timeCount > m_maxRamTime || m_dataList.size() * sizeof(TDataUnit) >= m_maxRamSize) {
            timeCount = GetSystemTimeCount();
            WriteDataToFile();
        }
    }
}

void NormalDataPart::OpenOrCreateFile(string dayCode) {
    if (dayCode == "") {
        dayCode = to_string(static_cast<int32_t>(GetSystemTimeCount() / MillisPerDay));
    }

    string dataFile = m_dataPath + NORMAL_DATA_FILE + dayCode + ".dat";
    string idxFile = m_dataPath + NORMAL_IDX_FILE + dayCode + ".dat";
    do {
        if (File::Exist(dataFile)) {
            break;
        }

        if (!Dir::Exist(m_dataPath)) {
            Dir::Create(m_dataPath);
        }

        OSFile osFile;
        DataFileMeta dataMeta;
        osFile.OpenNew(dataFile.c_str());
        osFile.GrowTo(20 * m_pageSize + sizeof(DataFileMeta));

        memset(&dataMeta, 0, sizeof(DataFileMeta));
        strncpy(dataMeta.fileTitle, NORMALDATA_FILE_TYPE_STR, sizeof(dataMeta.fileTitle));//文件头字符串
        dataMeta.pageSize = m_pageSize;//页大小
        dataMeta.dateCode = String::DecStringToInt(dayCode);//文件的天编码，即当前文件存储数据与1970-1-1之间的天数
        dataMeta.fileType = 0;//文件类型，普通文件为0，压缩文件为1
        dataMeta.readOnly = 1;//文件是否关闭，即是否可写。关闭为0，打开为1
        osFile.Write(&dataMeta, sizeof(DataFileMeta), 0);
        osFile.Close();
    } while (false);

    if (!File::Exist(idxFile)) {
        m_partIdx.Create(idxFile.c_str(), String::DecStringToInt(dayCode));
    }

    m_partIdx.Open(idxFile.c_str(), false);//打开普通数据页索引文件
    m_normalFile.OpenNormal(dataFile.c_str(), false);//打开普通数据文件
}

void NormalDataPart::WriteDataToFile() {
    list<TDataUnit> dataList;
    m_mutex.lock();
    dataList.splice(dataList.begin(), m_dataList);
    m_mutex.unlock();

    map<int32_t, PageInfo>::iterator mapIter;
    NormalDataPage normalPage;
    vector<NormalPageIdx> idxVec;
    char valBuf[NORMAL_DATA_LEN * 100];
    SpotManager *spotMgr = SpotManager::Instance();
    list<TDataUnit>::iterator iter = dataList.begin();

    for (iter; iter != dataList.end(); iter++) {
        NormalPageIdx nIdx;
        NormalDataHead nHead;
        nHead.pageCrc_ = 0;
        nHead.pageSize_ = m_pageSize;
        uint32_t curDateCode = static_cast<int32_t>(iter->iTstamp / MillisPerDay);
        if (!m_normalFile.IsOpen()) {
            OpenOrCreateFile(to_string(curDateCode));
            if (!m_normalFile.IsOpen()) {
                return;
            }
        }
        //检查日期变更，将当前普通数据文件关闭并重新创建
        uint32_t partCode = m_partIdx.GetPartCode();
        if (curDateCode != partCode) {
            std::unique_lock<mutex> fileLock(m_fileMutex);
            m_partIdx.WriteIdx(idxVec);
            m_partIdx.Close();
            idxVec.clear();

            uint32_t readOnly = 0;
            m_normalFile.Write(&readOnly, sizeof(uint32_t), 28);//28为该字段的位置，DataFileMeta结构体修改时需要注意
            m_normalFile.Close();
            OpenOrCreateFile(to_string(curDateCode));
        }

        //获取对应的int id
        int spotId = spotMgr->FindIdBySpotId(iter->sPointId);
        if (spotId < 0) {
            spotId = spotMgr->AddSpotId(iter->sPointId);
        }
        nHead.spotId_ = spotId;

        E_ERROR_XTSDB err = m_partIdx.GetIndex(spotId, iter->iTstamp, &nIdx);
        if (err == XTSDB_ERROR_NONE) {//查询到对应数据页索引
            size_t offset = sizeof(DataFileMeta) + (nIdx.pageNo - 1) * m_pageSize;
            mapIter = m_pageInfo.find(nIdx.pageNo);
            if (mapIter == m_pageInfo.end()) {
                m_normalFile.Read((void *) &nHead, sizeof(NormalDataHead), offset);
                PageInfo tempP;
                tempP.recCnt_ = nHead.recCnt_;
                tempP.idxTs_ = nHead.idxTs_;
                tempP.freeBytes_ = nHead.freeBytes_;
                m_pageInfo[nIdx.pageNo] = tempP;
            } else {
                nHead.recCnt_ = mapIter->second.recCnt_;
                nHead.freeBytes_ = mapIter->second.freeBytes_;
                nHead.idxTs_ = mapIter->second.idxTs_;
            }

            if (nHead.freeBytes_ >= NORMAL_DATA_LEN) {
                nHead.recCnt_++;
                nHead.pageNo_ = nIdx.pageNo;
                nHead.freeBytes_ -= NORMAL_DATA_LEN;
                m_pageInfo[nIdx.pageNo].recCnt_ = nHead.recCnt_;
                m_pageInfo[nIdx.pageNo].freeBytes_ = nHead.freeBytes_;
                m_normalFile.Write((void *) &nHead, sizeof(NormalDataHead), offset);

                memset(valBuf, 0, NORMAL_DATA_LEN);
                uint32_t ts = iter->iTstamp - nHead.idxTs_;
                memcpy(valBuf, &(ts), sizeof(uint32_t));
                memcpy(valBuf + sizeof(uint32_t), &(iter->val_), sizeof(uint64_t));
                offset += sizeof(NormalDataHead) + (nHead.recCnt_ - 1) * NORMAL_DATA_LEN;
                m_normalFile.Write(valBuf, NORMAL_DATA_LEN, offset);
                continue;
            }
        }
        //未找到数据页索引，或插入数据不成功情况下（当前页没有空间）
        int32_t pageNo = m_partIdx.GetMaxPageNo() + 1;
        m_partIdx.AddIdx(spotId, iter->iTstamp, pageNo);
        m_partIdx.GetIndex(spotId, iter->iTstamp, &nIdx);
        idxVec.push_back(nIdx);
        if (m_normalFile.FileSize() < sizeof(DataFileMeta) + nIdx.pageNo * m_pageSize) {
            m_normalFile.Grow(m_pageSize * 20);
        }

        PageInfo tempP;
        tempP.recCnt_ = 1;
        tempP.idxTs_ = iter->iTstamp;
        tempP.freeBytes_ = m_pageSize - sizeof(NormalDataHead) - NORMAL_DATA_LEN;
        m_pageInfo[nIdx.pageNo] = tempP;

        size_t offset = sizeof(DataFileMeta) + (nIdx.pageNo - 1) * m_pageSize;
        nHead.recCnt_ = tempP.recCnt_;
        nHead.freeBytes_ = tempP.freeBytes_;
        nHead.idxTs_ = tempP.idxTs_;
        nHead.pageNo_ = nIdx.pageNo;
        m_normalFile.Write((void *) &nHead, sizeof(NormalDataHead), offset);
        memset(valBuf, 0, NORMAL_DATA_LEN);
        uint32_t ts = iter->iTstamp - nHead.idxTs_;
        memcpy(valBuf, &(ts), sizeof(uint32_t));
        memcpy(valBuf + sizeof(uint32_t), &(iter->val_), sizeof(uint64_t));
        offset += sizeof(NormalDataHead) + (nHead.recCnt_ - 1) * NORMAL_DATA_LEN;
        m_normalFile.Write(valBuf, NORMAL_DATA_LEN, offset);
    }
    m_partIdx.WriteIdx(idxVec);
    m_normalFile.Sync();
    dataList.clear();
}

E_ERROR_XTSDB NormalDataPart::SearchRecData(const TWebParam *webParam, vector<TDataUnit> &dataVct) {
    std::unique_lock<mutex> fileLock(m_fileMutex);
    SpotManager *spotMgr = SpotManager::Instance();
    //获取对应的int id
    int spotId = spotMgr->FindIdBySpotId(webParam->SpotId);
    if (spotId < 0) {
        return XTSDB_SPOT_NOT_FOUND;
    }

    //列出目录下所有文件名称，检查是否有普通数据文件
    vector<string> filesVct;
    string path = String::StripRight(m_dataPath, "/");
    Dir::ScanDir(path, filesVct);
    int pageSize = m_pageSize;
    char *pTmpBuf = nullptr;
    for (string &fName : filesVct) {
        if (!String::Contain(fName, NORMAL_DATA_FILE)) {
            cout << "ContainString NORMAL_DATA_FILE " << fName << endl;
            continue;
        }

        int sp = fName.rfind("_");
        int ep = fName.rfind(".");
        string temp = fName.substr(sp + 1, ep - sp);
        int dateCode = String::DecStringToInt(temp);

        int bgTs = dateCode * MillisPerDay;
        int edTs = bgTs + MillisPerDay;
        if (bgTs > webParam->iTsEnd || edTs < webParam->iTsStart) {
            continue;
        }
        OSFile normalDataFile;
        if (normalDataFile.OpenNormal(fName.c_str(), false) != XTSDB_ERROR_NONE) {
            continue;
        }
        size_t fileSize = normalDataFile.FileSize();
        if (fileSize < sizeof(DataFileMeta)) {
            continue;
        }
        if (pTmpBuf == nullptr) {
            pTmpBuf = new char[pageSize];
            if (pTmpBuf == nullptr) {
                continue;
            }
        }
        if (normalDataFile.Read(pTmpBuf, sizeof(DataFileMeta), 0) != XTSDB_ERROR_NONE) {
            continue;
        }
        // 验证文件
        DataFileMeta *pMeta = (DataFileMeta *) pTmpBuf;
        if (strncmp(pMeta->fileTitle, NORMALDATA_FILE_TYPE_STR, FILE_TYPE_STR_LEN) != 0) {
            normalDataFile.Close();
            File::Delete(fName);
            continue;
        }
        int tempSize = pMeta->pageSize;
        if (pageSize < tempSize) {
            delete pTmpBuf;
            pTmpBuf = new(std::nothrow)char[tempSize];
            if (pTmpBuf == nullptr) {
                continue;
            }
            pageSize = tempSize;
        }
        //打开对应索引文件
        string idxFile = m_dataPath + NORMAL_IDX_FILE + to_string(pMeta->dateCode) + ".dat";
        NormalPartIdx normalPartIdx;
        if (normalPartIdx.Open(idxFile.c_str(), true) != XTSDB_ERROR_NONE) {
            File::Delete(fName);
            continue;
        }
        int64_t ts = webParam->iTsStart;
        while (true) {
            NormalPageIdx nIdx;
            E_ERROR_XTSDB err = normalPartIdx.GetIndex(spotId, ts, &nIdx);
            if (err != XTSDB_ERROR_NONE) {
                break;
            }

            if (nIdx.idxTs > webParam->iTsEnd) {
                break;
            }
            size_t offset = sizeof(DataFileMeta) + (nIdx.pageNo - 1) * tempSize;
            if (normalDataFile.Read(pTmpBuf, sizeof(DataFileMeta), offset) != XTSDB_ERROR_NONE) {
                break;
            }

            NormalDataPage normalPage;
            normalPage.Load((uint8_t *) pTmpBuf);
            normalPage.GetRecDataByTs(webParam->SpotId, webParam->iTsStart, webParam->iTsEnd, dataVct);

            err = normalPartIdx.GetNextIndex(spotId, ts, &nIdx);
            if (err != XTSDB_ERROR_NONE) {
                break;
            }
            ts = nIdx.idxTs;
        }

        normalPartIdx.Close();
        normalDataFile.Close();
    }
    if (pTmpBuf != nullptr) {
        delete pTmpBuf;
    }

    //查询list缓存数据
    list<TDataUnit>::iterator iter = m_dataList.begin();
    for (iter; iter != m_dataList.end(); iter++) {
        if (iter->sPointId == webParam->SpotId && iter->iTstamp >= webParam->iTsStart && iter->iTstamp <= webParam->iTsEnd) {
            dataVct.push_back(*iter);
        }
    }
}
