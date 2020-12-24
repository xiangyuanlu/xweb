#ifndef XWEB_NET_MANAGE
#define XWEB_NET_MANAGE

#include "../utils.h"

typedef struct NetConfig {
    string m_sInterfaceId;
    string m_sHardname;
    string m_sDhcp;
    string m_sGateway;
    string m_sIp;
    string m_sHwaddr;
    string m_sNetmask;
    string m_sDns1;
    string m_sDns2;
} S_NetConfig;

class NetManager {
public:
    NetManager();
    ~NetManager();
    NetManager(const NetManager &) = delete;
    NetManager &operator=(const NetManager &) = delete;

    E_ERROR searchInterface(const string &interfaceId, S_NetConfig &netConfig);
    void searchNetConfig();

    vector<S_NetConfig> getNetConfigs();
    E_ERROR setNetConfig(NetConfig &netConfig, int status = -1);

    int GetBondStatus();
    bool SetBondStatus(int status);

private:
    vector<S_NetConfig> m_vctInterface2Config; //eth0:config
};

#endif