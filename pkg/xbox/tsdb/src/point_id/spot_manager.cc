#include <thread>
#include <unistd.h>

#include "common/file.h"
#include "common/string.h"
#include "common/shell.h"

#include "SpotManager.h"
#include "configParam.h"

SpotManager *SpotManager::m_pSpotMgr = nullptr;

SpotManager::SpotManager() {
    ConfigManager *config = ConfigManager::Instance();
    TConfigParam cp;
    config->GetConfig(cp);
    m_SpotFile = cp.sPersistenceDir + "spot.txt";
    m_MaxId = 0;
    m_bThread = false;
    do {//加载文件
        if (!File::Exist(m_SpotFile)) {
            if (!Dir::Exist(cp.sPersistenceDir)) {
                Dir::Create(cp.sPersistenceDir);
            }
            string cmd = "touch " + m_SpotFile;
            Shell::ExecCmdWithoutResult(cmd);
            break;
        }

        string content = "";
        if (!File::Read(m_SpotFile, content)) {
            break;
        }

        if (content.size() == 0) {
            break;
        }

        vector<string> vLine;
        vLine = String::Split(content, "\n");
        if (vLine.size() == 0) {
            vLine.push_back(content);
        }

        for (int i = 0; i < vLine.size(); i++) {
            int pos = vLine[i].find(":");
            if (pos == string::npos) {
                continue;
            }
            int id = String::DecStringToInt(vLine[i].substr(0, pos));
            string sptId = vLine[i].substr(pos + 1, vLine[i].size());
            if (id >= m_MaxId) {
                m_MaxId = id;
            }
            m_PointMap[id] = sptId;
        }
    } while (false);
}

SpotManager::~SpotManager() {

}

int SpotManager::AddSpotId(const string &pointId) {
    m_mt.lock();
    m_MaxId++;
    m_PointMap[m_MaxId] = pointId;
    m_addIdContent += to_string(m_MaxId) + ":" + pointId + "\n";
    m_mt.unlock();


    if (!m_bThread) {
        m_bThread = true;
        std::thread writeThread(&SpotManager::WriteSpotIdToFile, this);
        writeThread.detach();
    }
    return m_MaxId;
}

int SpotManager::FindIdBySpotId(const string &pointId) {
    m_mt.lock();
    map<int, string>::iterator iter = m_PointMap.begin();
    for (iter; iter!=m_PointMap.end(); iter++) {
        if (iter->second.compare(pointId) == 0) {
            m_mt.unlock();
            return iter->first;
        }
    }
    m_mt.unlock();
    return -1;
}

void SpotManager::ClearAllId() {
    m_mt.lock();
    m_PointMap.clear();
    m_mt.unlock();
    string cmd = "rm -rf " + m_SpotFile;
    Shell::ExecCmdWithoutResult(cmd);
}

void SpotManager::WriteSpotIdToFile() {
    sleep(10); // 等待10s，再进行文件写入
    m_mt.lock();
    File::Append(m_SpotFile, m_addIdContent);
    m_addIdContent = "";
    m_mt.unlock();
    m_bThread = false;
}

