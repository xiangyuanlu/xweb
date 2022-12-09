//
// Created by wuzhixi on 2020/5/19.
//

#ifndef XSTD_SPOTMANAGER_H
#define XSTD_SPOTMANAGER_H

#include "xtsdb_define.h"

using namespace std;

class SpotManager {
public:
    static SpotManager *Instance() {
        if (m_pSpotMgr != nullptr) {
            return m_pSpotMgr;
        }
        m_pSpotMgr = new SpotManager();
        return m_pSpotMgr;
    }

    int FindIdBySpotId(const string &pointId);
    int AddSpotId(const string &pointId);
    void ClearAllId();

private:
    SpotManager();
    ~SpotManager();
    void WriteSpotIdToFile();
    static SpotManager *m_pSpotMgr;
    map<int, string> m_PointMap;
    int m_MaxId;
    mutex m_mt;
    string m_SpotFile;
    bool m_bThread;
    string m_addIdContent;
};

#endif //XSTD_SPOTMANAGER_H
