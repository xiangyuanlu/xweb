#include "net_manage.h"
#include "../../common/file_util.h"

NetManager::NetManager() {
    m_vctInterface2Config.clear();
}

NetManager::~NetManager() {

}

vector<S_NetConfig> NetManager::getNetConfigs() {
    return m_vctInterface2Config;
}

/*
auto lo
iface lo inet loopback

auto eth0
iface eth0 inet static
address 192.168.29.226
netmask 255.255.255.0
gateway 192.168.29.2

auto eth1
iface eth1 inet static
address 192.168.6.56
netmask 255.255.255.0
gateway 192.168.6.1
 */
void NetManager::searchNetConfig() {
    if (!CanAccess("/etc/network/interfaces")) {
        Errorf("/etc/network/interfaces not exist");
        return;
    }
    string result;
    string cmd = "cat /etc/network/interfaces";
    writeSystemCmdWithResultOriginal(cmd, result);
    //将interface根据\n\n进行切割
    vector<string> vctResult = splitString(result, "auto ");
    for (auto &result : vctResult) {
        S_NetConfig netConfig;
        if (searchInterface(result, netConfig) == ERROR_NONE) {
            m_vctInterface2Config.push_back(netConfig);
        }
    }
    if (m_vctInterface2Config.size() < 2) {
        Errorf("searchNetConfig: cannot parse net config");
    }
}

//解析每个interface内容
E_ERROR NetManager::searchInterface(const string &ethString, S_NetConfig &netConfig) {
    //非eth0 eth1的内容，不采用
    if (ethString.find("eth0") == string::npos && ethString.find("eth1") == string::npos) {
        Errorf("searchInterface:cannot found eth0 and eth1：%s", ethString.c_str());
        return ERROR_READ_FAIL;
    }
    //分析每一行内容
    vector<string> vctEthString = splitString(ethString, "\n");

    map<string, string> mapEth2LAN;
    mapEth2LAN["eth0"] = "LAN1";
    mapEth2LAN["eth1"] = "LAN2";

    for (int idx = 0; idx < vctEthString.size(); idx++) {
        string tempString = vctEthString[idx];
        if (tempString.find("eth0") != string::npos) {
            netConfig.m_sInterfaceId = "eth0";
        } else if (tempString.find("eth1") != string::npos) {
            netConfig.m_sInterfaceId = "eth1";
        }
        netConfig.m_sHardname = mapEth2LAN[netConfig.m_sInterfaceId];

        //以下的判断，都是基于先判断是否存在#，再判断正常存在

        auto getParam = [&](const string &patten, string &result) {
            if (tempString.find("#" + patten + " ") != string::npos) {
                result = "";
            } else if (tempString.find(patten + " ") != string::npos) {
                result = splitString(tempString, patten + " ")[0];
            }
        };

        getParam("address", netConfig.m_sIp);
        getParam("netmask", netConfig.m_sNetmask);
        getParam("gateway", netConfig.m_sGateway);
        getParam("address", netConfig.m_sIp);
    }
    string cmd = "ifconfig -a " + netConfig.m_sInterfaceId + " | grep HWaddr | awk -F 'HWaddr ' '{print $2}'";
    string result;
    if (writeSystemCmdWithResultNoEndl(cmd, result) == ERROR_NONE) {
        netConfig.m_sHwaddr = result;
    }

    netConfig.m_sDhcp = "0";
    netConfig.m_sDns1 = "";
    netConfig.m_sDns2 = "";
    return ERROR_NONE;
}

E_ERROR NetManager::setNetConfig(const NetConfig &netConfig) {
    if (netConfig.m_sInterfaceId != "eth0" && netConfig.m_sInterfaceId != "eth1") {
        Errorf("setNetConfig:cannot found eth0 and eth1");
        return ERROR_PARAM_ERROR;
    }

    string result;
    string cmd = "cat /etc/network/interfaces";
    writeSystemCmdWithResultOriginal(cmd, result);
    cmd = "cp /etc/network/interfaces /tmp";
    writeSystemCmdWithResultOriginal(cmd, result);
    vector<string> vctResult = splitString(result, "auto ");
    if (vctResult.size() == 0) {
        Errorf("setNetConfig fail, result size == 0");
        return ERROR_PARAM_ERROR;
    }
    string newContent;
    for (int i = 0; i < vctResult.size(); i++) {
        string tempString = vctResult[i];
        //查找到对应的interface，并写入新的内容
        std::vector<string> vctSrc = splitString(tempString, "\n");
        if (tempString.find(netConfig.m_sInterfaceId) != string::npos) {
            string ethString = "auto " + netConfig.m_sInterfaceId + "\n";
            ethString += "iface " + netConfig.m_sInterfaceId + " inet static\n";

            if (netConfig.m_sIp.size() == 0) {
                ethString += "#address\n";
            } else {
                ethString += "address " + netConfig.m_sIp + "\n";
            }

            if (netConfig.m_sNetmask.size() == 0) {
                ethString += "#netmask\n";
            } else {
                ethString += "netmask " + netConfig.m_sNetmask + "\n";
            }

            if (netConfig.m_sGateway == "...") { //网关为空
                ethString += "#gateway";
            } else {
                ethString += "gateway " + netConfig.m_sGateway;
            }

            newContent += ethString;
            if (i != (vctResult.size() - 1)) {
                newContent += "\n";
            }
        } else { //将其他内容保留下来
            if (tempString.find("iface") != string::npos) { //网口属性的，都要加上auto前缀
                newContent += "auto " + tempString;
            } else {
                newContent += tempString;
            }
            if (i != (vctResult.size() - 1)) {
                newContent += "\n";
            }
            continue;
        }
    }

    if (newContent.size() == 0 || newContent.find("eth0") == string::npos) {
        Errorf("setNetConfig fail, new content:%s", newContent.c_str());
        return ERROR_PARAM_ERROR;
    }
    //write new interface content to /etc/network/interfaces
    writeSystemCmdWithoutResult("echo \"" + newContent + "\" > /etc/network/interfaces");

    if (netConfig.m_sGateway != "...") {
        string cmd = "[ x`route -n | grep " + netConfig.m_sGateway + "| awk '{print $1}'` != x ] || /sbin/route add default gw " + netConfig.m_sGateway + " dev " + netConfig.m_sInterfaceId;
        writeSystemCmdWithoutResult(cmd);
    }

    auto setnetworkHandler = [=]() {
        WaitTimeout(5000); // 等待5000ms，足够回复resp给网页的时间
        Errorf("start change network");
        writeSystemCmdWithoutResult("/bin/sh /xbrother/app/xtemplate/set_network.sh " + netConfig.m_sInterfaceId);
    };
    std::thread rebootThread(setnetworkHandler);
    rebootThread.detach();

    return ERROR_NONE;
}
