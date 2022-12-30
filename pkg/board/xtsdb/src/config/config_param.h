#pragma once

#include "xtsdb_define.h"
#include "CJsonObject.h"

using namespace std;

class ConfigManager {
public:
    static ConfigManager *Instance() {
        if (m_pConfig != nullptr) {
            return m_pConfig;
        }
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_pConfig == nullptr) {
            m_pConfig = new ConfigManager();
        }
        return m_pConfig;
    }
    bool SetConfig(const TConfigParam &confParam);
    void GetConfig(TConfigParam &confParam);
    bool SetConfigPath(const string &confPath);
    bool IsStorageEnabled();

    unsigned int GetMaxSpotMemoryCount();
    unsigned int GetSpotMemoryTimeInterval();
    unsigned int GetPersistenceTime();

    bool TfExist();

private:
    ConfigManager();
    ~ConfigManager();
    static ConfigManager *m_pConfig;
    static mutex m_mutex;

private:
    void init();

private:
    TConfigParam m_confParam;
    string m_confFile;
    std::mutex m_mt;
};
