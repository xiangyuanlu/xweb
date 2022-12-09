#pragma once

#include <iostream>
#include <mutex>
#include "common/CJsonObject.h"
using namespace std;

struct T_ConfigLogger {
    string sDir;
    int iLevel;
    bool bStderr;
    int iSize;
    int iFileCount;
    int iTtl;
};

struct T_ConfigSpdLogger {
    int iLevel;
    string sPath;
    int iFileCnt;
    int iFileMaxSize;
    bool bConsole;
};

struct T_ConfigGlobal {
    string sConfigDir;

};

struct T_ConfigMqtt {
    string sBrokerIp;
    int iBrokerPort;
    string sUsername;
    string sPassword;

    string sTopicPub;//Device to Broker
    string sTopicSub;//broker to device
    string sTopicWill;//broker to device
    string sDirPersistance;
    bool bPersistance;
};

struct T_ConfigTunnel {
    string sPathPublicKey;
    string sPathAuthorized;
    string sPathAutossh;
};

struct T_ConfigNetbuilder {
    int iSlaveListenPort;
    int iHostListenPort;
    int iMaxSlaveCount;
};

//-------------------------------------------------------------------------------------------------------
class XConfigJson {
public:
    static XConfigJson *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new XConfigJson();
        return m_pInst;
    }

    T_ConfigLogger GetConfigLogger();
    bool GetConfigSpdLogger(T_ConfigSpdLogger &config);
    bool GetConfigGlobal(T_ConfigGlobal &config);
    bool GetConfigMqtt(T_ConfigMqtt &config);
    bool GetConfigTunnel(T_ConfigTunnel &config);
    bool GetConfigNetbuilder(T_ConfigNetbuilder &config);
    bool GetPublicIpArray(std::vector<string> &array_ip);

    string GetSn();
    void Init();

private:
    static XConfigJson *m_pInst;
    XConfigJson();
    ~XConfigJson() {
    }


private:
    CJsonObject m_jsonObjRoot;

};
