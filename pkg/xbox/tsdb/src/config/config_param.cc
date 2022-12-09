#include "configParam.h"
#include "common/shell.h"
#include "common/file.h"

using namespace std;
ConfigManager *ConfigManager::m_pConfig = nullptr;

ConfigManager::ConfigManager() {
    m_confFile = "/xbrother/data/xstdb/xstd.json";
}

ConfigManager::~ConfigManager() {
}

E_ERROR_XTSDB ConfigManager::SetConfig(const string &confPath) {
    if (confPath != "") {
        m_confFile = confPath;
    }
}

E_ERROR_XTSDB ConfigManager::SetConfig(const TConfigParam &confParam) {
    m_mt.lock();
    if (confParam.sConfigFilePath.size() > 0 && confParam.sConfigFilePath.compare(m_confFile) != 0) {
        //删除原配置文件
        string cmd = "rm -rf " + m_confFile;
        Shell::ExecCmdWithoutResult(cmd);

        //创建新配置文件
        m_confFile = confParam.sConfigFilePath;
        int pos = m_confFile.rfind("/");
        string dir = "/xbrother/data/xstdb";
        if (pos != string::npos) {
            dir = m_confFile.substr(0, pos);
        }

        if (!Dir::Exist(dir)) {
            Dir::Create(dir);
        }

        cmd = "touch " + m_confFile;
        Shell::ExecCmdWithoutResult(cmd);
    }

    CJsonObject configObj;
    configObj.Set("pageSize", confParam.iPageSize);
    configObj.Set("maxRamTime", confParam.iMaxRamTime);
    configObj.Set("maxRamSize", confParam.iMaxRamSize);
    configObj.Set("maxPersistenceTime", confParam.iMaxPersistenceTime);
    configObj.Set("maxSearchTime", confParam.iMaxSearchTime);
    configObj.Set("maxSearchPoint", confParam.iMaxSearchPoint);
    configObj.Set("persistenceDir", confParam.sPersistenceDir);
    if (confParam.bStorage) {
        configObj.Set("bStorage", 1);
    } else {
        configObj.Set("bStorage", 0);
    }

    configObj.SaveFile(m_confFile);
    m_mt.unlock();
    return XTSDB_ERROR_NONE;
}

E_ERROR_XTSDB ConfigManager::GetConfig(TConfigParam &confParam) {
    m_mt.lock();
    CJsonObject configObj;
    if (!configObj.ParseFile(m_confFile)){
        //没有配置文件，使用默认设置
        confParam.sConfigFilePath = m_confFile;
        confParam.iPageSize = 32*1024;//32k
        confParam.iMaxRamTime = 60;//60s
        confParam.iMaxRamSize = 1024*1024;//1M
        confParam.iMaxPersistenceTime = 90;//90天
        confParam.iMaxSearchTime = 3;//3天
        confParam.iMaxSearchPoint = 50;//50测点
        confParam.sPersistenceDir = "/media/mmcblk0p1/xstdb/";
        m_mt.unlock();
        return XTSDB_ERROR_NONE;
    }
    int bStorage = 1;
    confParam.sConfigFilePath = m_confFile;
    configObj.Get("pageSize", confParam.iPageSize);
    configObj.Get("maxRamTime", confParam.iMaxRamTime);
    configObj.Get("maxRamSize", confParam.iMaxRamSize);
    configObj.Get("maxPersistenceTime", confParam.iMaxPersistenceTime);
    configObj.Get("maxSearchTime", confParam.iMaxSearchTime);
    configObj.Get("maxSearchPoint", confParam.iMaxSearchPoint);
    configObj.Get("persistenceDir", confParam.sPersistenceDir);
    configObj.Get("bStorage", bStorage);
    confParam.bStorage = bStorage;
    confParam.iPageSize *= 1024;
    confParam.iMaxRamSize *= 1024*1024;
    m_mt.unlock();
    return XTSDB_ERROR_NONE;
}


