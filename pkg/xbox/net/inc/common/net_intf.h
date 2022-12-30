#pragma once

struct T_NetIntfConfig {
    string sIntfId;
    string sHardname;
    string sDhcp;
    string sGateway;
    string sIp;
    string sHwaddr;
    string sNetmask;
    string sDns1;
    string sDns2;
};

class NetIntf {
public:
    static string GetIp(const string &intf_id = "eth0");
    static bool GetConfig(const string &intf_id, T_NetIntfConfig &config);
    static bool GetConfigs(map<string, T_NetIntfConfig> &mapIntf2Config);
    static bool SetConfig(const T_NetIntfConfig &config);
};
