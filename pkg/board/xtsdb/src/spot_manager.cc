#include <thread>
#include <iostream>
#include <fstream>
#include <list>
#include <unistd.h>

#include "file_util.h"
#include "string_util.h"
#include "shell_util.h"

#include "config_param.h"
#include "spot_manager.h"

SpotManager *SpotManager::m_pSpotMgr = nullptr;
std::mutex SpotManager::m_obj_mutex;

SpotManager::SpotManager() {
    ConfigManager *config = ConfigManager::Instance();
    TConfigParam cp;
    config->GetConfig(cp);
    m_SpotFile = cp.sPersistenceDir + "spot.txt";
    m_iMaxId = 0;
    m_bThread = false;
    do {//加载文件
        if (!CanAccess(m_SpotFile)) {
            if (!CanAccess(cp.sPersistenceDir)) {
                mkdir(cp.sPersistenceDir);
            }
            string cmd = "touch " + m_SpotFile;
            ExecCmdWithoutResult(cmd);
            break;
        }
#if 0
        string content = "";
        if (!ReadFile(m_SpotFile, content)) {
            break;
        }
        if (content.size() == 0) {
            break;
        }
#endif
        list<string> lines;
        if (!ReadFileLines(m_SpotFile, lines)) {
            break;
        }

        for (auto s : lines) {
            int pos = s.find(":");
            if (pos == string::npos) {
                continue;
            }
            int id = DecStringToInt(s.substr(0, pos));
            string sptId = s.substr(pos + 1, s.size());
            if (id >= m_iMaxId) {
                m_iMaxId = id;
            }
            m_PointMap[sptId] = id;
        }
    } while (false);
}

SpotManager::~SpotManager() {

}

int SpotManager::GetIdCount() {
    return m_iMaxId;
}

int SpotManager::AddSpotId(const string &pointId) {
    m_mt.lock();
    if (m_PointMap.find(pointId) == m_PointMap.end()) {
        m_iMaxId++;
        m_PointMap[pointId] = m_iMaxId;
        m_addIdContent += to_string(m_iMaxId) + ":" + pointId + "\n";
    }
    m_mt.unlock();

    if (!m_bThread) {
        m_bThread = true;
        std::thread writeThread(&SpotManager::WriteSpotIdToFile, this);
        writeThread.detach();
    }
    return m_iMaxId;
}

int SpotManager::FindIdBySpotId(const string &pointId) {
    map<string, int>::iterator iter = m_PointMap.find(pointId);
    if (iter != m_PointMap.end()) {
        return iter->second;
    }
    return -1;
}

void SpotManager::ClearAllId() {
    m_mt.lock();
    m_PointMap.clear();
    m_mt.unlock();
    string cmd = "rm -rf " + m_SpotFile;
    ExecCmdWithoutResult(cmd);
}

void SpotManager::WriteSpotIdToFile() {
    std::this_thread::sleep_for(std::chrono::seconds(30)); // 等待30s，再进行文件写入
    m_mt.lock();
    WriteFileAdd(m_SpotFile, m_addIdContent);
    m_addIdContent = "";
    m_mt.unlock();
    m_bThread = false;
}

