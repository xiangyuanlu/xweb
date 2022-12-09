#include "config_param.h"
#include "shell_util.h"
#include "file_util.h"

using namespace std;
ConfigManager *ConfigManager::m_pConfig = nullptr;
mutex ConfigManager::m_mutex;

ConfigManager::ConfigManager() {
    m_confFile = "/xbrother/app/xboard/config/xtsdb.json";
    init();
}

ConfigManager::~ConfigManager() {
}

bool ConfigManager::SetConfigPath(const string &confPath) {
    if (confPath != "") {
        m_confFile = confPath;
        init();
        return true;
    }
    return false;
}

void ConfigManager::GetConfig(TConfigParam &confParam) {
    confParam = m_confParam;
}

bool ConfigManager::SetConfig(const TConfigParam &confParam) {
    m_mt.lock();
    m_confParam = confParam;

    if (confParam.sConfigFilePath.size() > 0 && confParam.sConfigFilePath.compare(m_confFile) != 0) {
        //删除原配置文件
        string cmd = "rm -rf " + m_confFile;
        ExecCmdWithoutResult(cmd);

        //创建新配置文件
        m_confFile = confParam.sConfigFilePath;
        int pos = m_confFile.rfind("/");
        string dir;
        if (pos != string::npos) {
            dir = m_confFile.substr(0, pos);
        } else {
            m_mt.unlock();
            return false;
        }

        if (!CanAccess(dir)) {
            cmd = "mkdir -p " + dir;
            ExecCmdWithoutResult(cmd);
        }

        cmd = "touch " + m_confFile;
        ExecCmdWithoutResult(cmd);
    }

    CJsonObject configObj;
    configObj.Set("iSpotMemoryTimeInterval_second", confParam.iSpotMemoryTimeInterval);
    configObj.Set("iMaxSpotMemoryCount", confParam.iMaxSpotMemoryCount);
    configObj.Set("iMaxSearchTimeLength_day", confParam.iMaxSearchTimeLength);
    configObj.Set("iMaxSearchPointCount", confParam.iMaxSearchPointCount);
    configObj.Set("iMaxPersistenceTime_day", confParam.iMaxPersistenceTime);
    configObj.Add("bStorage", confParam.bStorage, confParam.bStorage);
    configObj.Set("sPersistenceDir", confParam.sPersistenceDir);
    configObj.SaveFile(m_confFile);

    m_mt.unlock();
    return true;
}

void ConfigManager::init() {
    m_mt.lock();
    CJsonObject configObj;
    if (!configObj.BindFile(m_confFile)) {
        //没有配置文件，使用默认设置
        m_confParam.sConfigFilePath = m_confFile;
        m_confParam.sPersistenceDir = "/media/mmcblk0p1/xtsdb/";
        m_confParam.bStorage = true;
        m_confParam.iSpotMemoryTimeInterval = 60; // 60s
        m_confParam.iMaxSpotMemoryCount = 10;//10
        m_confParam.iMaxSearchTimeLength = 3;//3 day
        m_confParam.iMaxSearchPointCount = 50;//50测点
        m_confParam.iMaxPersistenceTime = 30;//30天

        m_mt.unlock();
        return;
    }

    m_confParam.sConfigFilePath = m_confFile;
    configObj.Get("iSpotMemoryTimeInterval_second", m_confParam.iSpotMemoryTimeInterval);
    configObj.Get("iMaxSpotMemoryCount", m_confParam.iMaxSpotMemoryCount);
    configObj.Get("iMaxSearchTimeLength_day", m_confParam.iMaxSearchTimeLength);
    configObj.Get("iMaxSearchPointCount", m_confParam.iMaxSearchPointCount);
    configObj.Get("iMaxPersistenceTime_day", m_confParam.iMaxPersistenceTime);
    configObj.Get("bStorage", m_confParam.bStorage);
    configObj.Get("sPersistenceDir", m_confParam.sPersistenceDir);
    m_mt.unlock();
    return;
}

bool ConfigManager::IsStorageEnabled() {
    return m_confParam.bStorage;
}

bool ConfigManager::TfExist() {
    if (CanAccess("/dev/mmcblk0p1")) {
        return true;
    }
    return false;
}

unsigned int ConfigManager::GetMaxSpotMemoryCount() {
    return m_confParam.iMaxSpotMemoryCount;
}

unsigned int ConfigManager::GetSpotMemoryTimeInterval() {
    return m_confParam.iSpotMemoryTimeInterval;
}

unsigned int ConfigManager::GetPersistenceTime() {
    return m_confParam.iMaxPersistenceTime;
}