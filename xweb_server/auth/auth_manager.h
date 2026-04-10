#ifndef XWEB_AUTH_H
#define XWEB_AUTH_H

#include "utils.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <atomic>
#include <unordered_set>

using namespace std;

class AuthManager {
public:
    AuthManager(const AuthManager &) = delete;

    AuthManager &operator=(const AuthManager &) = delete;

    static AuthManager *Instance() {
        if (m_pAuth != nullptr) {
            return m_pAuth;
        }
        m_pAuth = new AuthManager();
        return m_pAuth;
    }

    bool Init(const string &authFile);

    bool Login(const string &host, const string &account, const string &password, string &session);

    bool Logout(const string &session);

    bool CheckAuth(const string &ip, const string &cookie);

    bool ChangePassword(const string &session, const string &oldPassword, const string &newPassword);

    // 备机接收主机会话同步
    bool ApplySessionSync(const string &op, const string &session, int timestamp, const string &account,
                          const string &authKey);
    const string &GetSyncAuthKey() const { return m_sSyncAuthKey; }

private:
    bool cacheSession();
    bool loadHaSyncConfig();
    void loadIpWhitelistConfig();
    void syncSessionToPeer(const string &op, const string &session, int timestamp, const string &account);
    bool isSyncEnabled() const { return m_bSyncEnabled.load(); }
    bool isWhitelistedIp(const string &ip) const;

private:
    AuthManager();

    ~AuthManager();

    static AuthManager *m_pAuth;
    string m_sAuthFile;
    std::mutex m_mt;
    unordered_map<string, string> m_mAccountMap;
    unordered_map<string, std::pair<int, string>> m_mSessionMap;
    unordered_map<string, string> m_mLocalSessionMap;
    std::atomic<bool> m_bSyncEnabled{false};
    string m_sPeerIp;
    int m_nPeerPort{18080};
    string m_sSyncAuthKey;
    bool m_ipWhitelistEnabled{false};
    std::unordered_set<string> m_ipWhitelist;
};

class LocalIPChecker {
public:
    // 获取本机所有IP地址
    static std::vector<std::string> getLocalIPs() {
        std::vector<std::string> localIPs;
        struct ifaddrs *ifaddr, *ifa;

        if (getifaddrs(&ifaddr) == -1) {
            perror("getifaddrs");
            return localIPs;
        }

        // 遍历所有网络接口
        for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
            if (ifa->ifa_addr == NULL) {
                continue;
            }

            // 检查IPv4地址
            if (ifa->ifa_addr->sa_family == AF_INET) {
                struct sockaddr_in *addr = (struct sockaddr_in *)ifa->ifa_addr;
                char ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &addr->sin_addr, ip, INET_ADDRSTRLEN);
                localIPs.push_back(ip);
            }
            // 检查IPv6地址
            else if (ifa->ifa_addr->sa_family == AF_INET6) {
                struct sockaddr_in6 *addr = (struct sockaddr_in6 *)ifa->ifa_addr;
                char ip[INET6_ADDRSTRLEN];
                inet_ntop(AF_INET6, &addr->sin6_addr, ip, INET6_ADDRSTRLEN);
                localIPs.push_back(ip);
            }
        }

        freeifaddrs(ifaddr);
        return localIPs;
    }

    // 检查指定IP是否为本机IP
    static bool isLocalIP(const std::string& ip) {
        std::vector<std::string> localIPs = getLocalIPs();

        for (const auto& localIP : localIPs) {
            if (ip == localIP) {
                return true;
            }
        }

        return false;
    }
};

#endif
