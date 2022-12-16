#pragma once

#include "xtsdb_define.h"

using namespace std;

class SpotManager {
public:
    static SpotManager *Instance() {
        if (m_pSpotMgr != nullptr) {
            return m_pSpotMgr;
        }
        std::unique_lock<std::mutex> lock(m_obj_mutex);
        if (m_pSpotMgr == nullptr) {
            m_pSpotMgr = new SpotManager();
        }
        return m_pSpotMgr;
    }

    int FindIdBySpotId(const string &pointId);

    int AddSpotId(const string &pointId);

    int GetIdCount();

    void ClearAllId();

private:
    SpotManager();
    ~SpotManager();
    static SpotManager *m_pSpotMgr;
    static mutex m_obj_mutex;

    void WriteSpotIdToFile();

private:
    map<string , int> m_PointMap;
    int m_iMaxId;
    mutex m_mt;
    string m_SpotFile;
    bool m_bThread;
    string m_addIdContent;
};
