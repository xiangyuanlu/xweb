#include <thread>
#include <unistd.h>

#include "common/file.h"
#include "common/string.h"
#include "common/time.h"

#include "configParam.h"
#include "comp_data_part.h"
#include "normal_part_idx.h"
#include "comp_part_builder.h"
#include "uncomp_data_page.h"


CompDataPart *CompDataPart::m_pCompPart = nullptr;

CompDataPart::CompDataPart() {
    //获取配置
    TConfigParam cParam;
    ConfigManager::Instance()->GetConfig(cParam);

    //获取数据存储文件路径
    m_dataPath = String::EndWith(cParam.sPersistenceDir, "/") ? cParam.sPersistenceDir : (cParam.sPersistenceDir + "/");
    m_pageSize = cParam.iPageSize;
    m_PauseFlag = false;

    if (cParam.bStorage) {
        m_Running = true;
        std::thread taskThread(&CompDataPart::CompFileTask, this);
        taskThread.detach();
    }
}

CompDataPart::~CompDataPart() {
}

E_ERROR_XTSDB CompDataPart::SearchRecData(const TWebParam *webParam, vector<TDataUnit> &dataVct) {
    vector<int64_t> fileTsVec;
    GetCompFileTsList(fileTsVec);

    for (int64_t &fileTs : fileTsVec) {
        int bgTs = fileTs * MillisPerDay;
        int edTs = bgTs + MillisPerDay;
        if (bgTs > webParam->iTsEnd || edTs < webParam->iTsStart) {
            continue;
        }
        string fName = m_dataPath + COMP_DATA_FILE + to_string(fileTs) + ".dat";
        UnCompDataPart unComp;
        if (unComp.InitDataFile(fName) == XTSDB_ERROR_NONE) {
            unComp.GetRecord(webParam->SpotId, webParam->iTsStart, webParam->iTsEnd, dataVct);
        }
    }
    return XTSDB_ERROR_NONE;
}

void CompDataPart::GetCompFileTsList(vector<int64_t> &fileTsVec) {
    vector<string> filesVct;
    string path = String::StripRight(m_dataPath, "/");
    Dir::ScanDir(path, filesVct);
    for (string &fName : filesVct) {
        if (!String::Contain(fName, COMP_DATA_FILE)) {
            continue;
        }
        int sp = fName.rfind("_");
        int ep = fName.rfind(".");
        string temp = fName.substr(sp + 1, ep - sp);
        int dateCode = String::DecStringToInt(temp);
        fileTsVec.push_back(dateCode);
    }
    std::sort(fileTsVec.begin(), fileTsVec.end());
}

void CompDataPart::ThreadPause() {
    //需要加锁保证线程已经暂停运行，没有进行压缩操作
    std::unique_lock<mutex> fileLock(m_mt);
    m_PauseFlag = true;
}

void CompDataPart::ThreadRestart() {
    m_PauseFlag = false;
}

void CompDataPart::CompFileTask() {
    while (m_Running) {
        msleep(5000);
        if (!m_PauseFlag) {
            CompNormalFile();
        }
    }
}

void CompDataPart::CompNormalFile() {
    std::unique_lock<mutex> fileLock(m_mt);
    //列出目录下所有文件名称，检查是否有普通数据文件
    vector<string> filesVct;
    string path = String::StripRight(m_dataPath, "/");
    Dir::ScanDir(path, filesVct);
    int pageSize = m_pageSize;
    char *pTmpBuf = nullptr;
    for (string &fName : filesVct) {
        if (m_PauseFlag) {
            return;
        }
        if (!String::Contain(fName, NORMAL_DATA_FILE)) {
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
            pTmpBuf = new(std::nothrow)char[pageSize];
            if (pTmpBuf == nullptr) {
                return;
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
        int curDay = static_cast<int32_t>(GetSystemTimeCount() / MillisPerDay);
        if (pMeta->readOnly == 1 && pMeta->dateCode >= curDay) {
            continue;
        }

        if (pageSize < pMeta->pageSize) {
            delete pTmpBuf;
            pTmpBuf = new(std::nothrow)char[pMeta->pageSize];
            if (pTmpBuf == nullptr) {
                continue;
            }
            pageSize = pMeta->pageSize;
        }
        //打开对应索引文件
        string idxFile = m_dataPath + NORMAL_IDX_FILE + to_string(pMeta->dateCode) + ".dat";
        NormalPartIdx normalPartIdx;
        if (normalPartIdx.Open(idxFile.c_str(), true) != XTSDB_ERROR_NONE) {
            normalDataFile.Close();
            File::Delete(fName);
            continue;
        }
        CompPartBuilder builder;
        builder.Create(pMeta->dateCode, pMeta->pageSize, m_dataPath.c_str());
        uint32_t pSize = pMeta->pageSize;
        //获取所有测点id和对应的页索引
        vector<int64_t> spotIdVec;
        normalPartIdx.GetAllSpotId(spotIdVec);
        for (int64_t &spotId : spotIdVec) {
            // 获取每个测点的所有页数据索引
            NormalPageIdx pageIdx;
            if (normalPartIdx.GetIndex(spotId, 0, &pageIdx) != XTSDB_ERROR_NONE) {
                break;
            }
            int offset = sizeof(DataFileMeta) + (pageIdx.pageNo - 1) * pSize;
            if (normalDataFile.Read(pTmpBuf, pSize, offset) != XTSDB_ERROR_NONE) {
                continue;
            }
            builder.Append((uint8_t *) pTmpBuf);
            while (true) {
                if (m_PauseFlag) {
                    normalPartIdx.Close();
                    normalDataFile.Close();
                    if (pTmpBuf != nullptr) {
                        delete pTmpBuf; pTmpBuf = nullptr;
                    }
                    return;
                }
                if (normalPartIdx.GetNextIndex(spotId, pageIdx.idxTs, &pageIdx) != XTSDB_ERROR_NONE) {
                    break;
                }

                int offset = sizeof(DataFileMeta) + (pageIdx.pageNo - 1) * pSize;
                if (normalDataFile.Read(pTmpBuf, sizeof(DataFileMeta), offset) != XTSDB_ERROR_NONE) {
                    continue;
                }
                builder.Append((uint8_t *) pTmpBuf);
                msleep(100);
            }
        }
        builder.Finish();
        normalPartIdx.Close();
        normalDataFile.Close();
        File::Delete(fName);
        File::Delete(idxFile);
    }
    if (pTmpBuf != nullptr) {
        delete pTmpBuf; pTmpBuf = nullptr;
    }
}
