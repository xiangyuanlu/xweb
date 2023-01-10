//
// Created by wuzhixi on 2020/5/11.
//
#pragma once

#include "xtsdb_define.h"
#include "common/CJsonObject.h"

using namespace std;

class ConfigManager {
public:
    static ConfigManager *Instance() {
        if (m_pConfig != nullptr) {
            return m_pConfig;
        }
        m_pConfig = new ConfigManager();
        return m_pConfig;
    }
    E_ERROR_XTSDB SetConfig(const TConfigParam &confParam);
    E_ERROR_XTSDB GetConfig(TConfigParam &confParam);
    E_ERROR_XTSDB SetConfig(const string &confPath);

private:
    ConfigManager();
    ~ConfigManager();
    static ConfigManager *m_pConfig;

private:
    string m_confFile;
    mutex m_mt;
};
