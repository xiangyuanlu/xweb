#include <uuid/uuid.h>
#include <cinatra/client_factory.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cctype>
#include <sstream>
#include "common/json_config.h"
#include "auth_manager.h"

using namespace std;

AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {
}

AuthManager::~AuthManager() {
}

bool AuthManager::Init(const string &authFile) {
    m_sAuthFile = authFile;
    loadIpWhitelistConfig();
    // 先加载 HA 会话同步配置，避免因缓存文件不存在导致提前 return 而未启用同步
    loadHaSyncConfig();
    CJsonObject authObj;
    if (!authObj.ParseFile(authFile)) {
        return false;
    }

    CJsonObject usersObj = authObj["users"];
    if (!usersObj.IsArray()) {
        return false;
    }

    for (int i = 0; i < usersObj.GetArraySize(); i++) {
        string account;
        string password;
        usersObj[i].Get("account", account);
        usersObj[i].Get("password", password);
        m_mAccountMap[account] = password;
    }

    CJsonObject cacheObj;
    if (!cacheObj.ParseFile("/tmp/auth_cache.json")) {
        return true;
    }

    if (!cacheObj["sessions"].IsArray()) {
        return true;
    }

    for (int i = 0; i < cacheObj["sessions"].GetArraySize(); i++) {
        string session;
        int timestamp;
        string account;

        cacheObj["sessions"][i].Get("session", session);
        cacheObj["sessions"][i].Get("timestamp", timestamp);
        cacheObj["sessions"][i].Get("account", account);
        std::pair<int, string> x;
        x.first = timestamp;
        x.second = account;
        m_mSessionMap[session] = x;
    }

    return true;
}

// Login 使用host，account，password 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
bool AuthManager::Login(const string &host, const string &account, const string &password, string &session) {
    m_mt.lock();
    auto passwd = m_mAccountMap[account];
    m_mt.unlock();
    if (passwd != password) {
        return false;
    }
    genUUID(session);
    m_mt.lock();
    // 每次登陆，先扫描一次，清理掉过期的session
    int now = time(NULL);
    std::vector<string> delSessions;
    for (auto &iter:m_mSessionMap) {
        if (now - iter.second.first > 3600) {
            auto it = m_mLocalSessionMap.find(iter.first);
            if (it != m_mLocalSessionMap.end()) {
                continue;
            }
            // 超时
            delSessions.push_back(iter.first);
        }
    }
    for (auto &s:delSessions) {
        m_mSessionMap.erase(s);
    }
    std::pair<int, string> x;
    x.first = now;
    x.second = account;
    m_mSessionMap[session] = x;
    if (LocalIPChecker::isLocalIP(host)) {
        m_mLocalSessionMap[host] = session;
    }
    cacheSession();
    m_mt.unlock();
    syncSessionToPeer("upsert", session, now, account);

    return true;
}

bool AuthManager::cacheSession() {
    CJsonObject cacheObj;
    cacheObj.AddEmptySubArray("sessions");
    for (auto &iter:m_mSessionMap) {
        CJsonObject sessionObj;
        sessionObj.Set("session", iter.first);
        sessionObj.Set("timestamp", iter.second.first);
        sessionObj.Set("account", iter.second.second);

        cacheObj["sessions"].Add(sessionObj);
    }
    cacheObj.SaveFile("/tmp/auth_cache.json");
    return true;
}


bool AuthManager::Logout(const string &session) {
    std::string account;
    int ts = 0;
    m_mt.lock();
    auto it = m_mSessionMap.find(session);
    if (it != m_mSessionMap.end()) {
        ts = it->second.first;
        account = it->second.second;
    }
    m_mSessionMap.erase(session);
    cacheSession();
    m_mt.unlock();
    syncSessionToPeer("delete", session, ts, account);
    return true;
}

bool AuthManager::ChangePassword(const string &cookie, const string &oldPassword, const string &newPassword) {
    map<string, string> cookieMap;
    String::ToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    auto username = x.second;

    CJsonObject authObj;
    if (!authObj.ParseFile(m_sAuthFile)) {
        return false;
    }

    CJsonObject &usersObj = authObj["users"];
    if (!usersObj.IsArray()) {
        return false;
    }

    for (int i = 0; i < usersObj.GetArraySize(); i++) {
        string account;
        usersObj[i].Get("account", account);
        if (username != account) {
            continue;
        }
        string password;
        usersObj[i].Get("password", password);
        if (oldPassword != password) {
            return false;
        }
        m_mt.lock();
        m_mAccountMap[account] = newPassword;
        m_mt.unlock();
        usersObj[i].Set("password", newPassword);
    }
    if (!authObj.SaveFile(m_sAuthFile)) {
        m_mt.lock();
        m_mAccountMap[username] = oldPassword;
        m_mt.unlock();
        return false;
    }
    return true;
}

bool AuthManager::CheckAuth(const string &ip, const string &cookie) {
    // 白名单 IP 直接放行（用于内网可信终端免登录）
    if (isWhitelistedIp(ip)) {
        return true;
    }

    map<string, string> cookieMap;
    String::ToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    if (x.first == 0) {
        // 未登录过
        return false;
    }

    if (time(NULL) - x.first > 3600) {
        //登录超时
        if (!LocalIPChecker::isLocalIP(ip)) {
            return false;
        }
    }
    // 更新时间戳
    m_mt.lock();
    x.first = time(NULL);
    m_mt.unlock();

    return true;
}

void AuthManager::loadIpWhitelistConfig() {
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    auto itEnable = globalCfg.find("auth_ip_whitelist_enable");
    auto itList = globalCfg.find("auth_ip_whitelist");
    m_ipWhitelistEnabled = (itEnable != globalCfg.end() && itEnable->second == "true");
    m_ipWhitelist.clear();
    if (!m_ipWhitelistEnabled || itList == globalCfg.end()) {
        return;
    }

    std::stringstream ss(itList->second);
    std::string item;
    while (std::getline(ss, item, ',')) {
        // trim
        item.erase(item.begin(), std::find_if(item.begin(), item.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        item.erase(std::find_if(item.rbegin(), item.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), item.end());
        if (!item.empty()) {
            m_ipWhitelist.insert(item);
        }
    }
    Infof("AuthManager IP whitelist enabled, size=%d", (int)m_ipWhitelist.size());
}

bool AuthManager::isWhitelistedIp(const string &ip) const {
    if (!m_ipWhitelistEnabled) return false;
    return m_ipWhitelist.find(ip) != m_ipWhitelist.end();
}

bool AuthManager::loadHaSyncConfig() {
    // 1) 优先读取 xweb 自身配置，避免依赖 xboard 配置文件
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    auto itEnable = globalCfg.find("ha_session_sync_enable");
    auto itPeerIp = globalCfg.find("ha_session_sync_peer_ip");
    auto itPeerPort = globalCfg.find("ha_session_sync_peer_port");
    auto itAuthKey = globalCfg.find("ha_session_sync_auth_key");
    if (itEnable != globalCfg.end() && itEnable->second == "true" &&
        itPeerIp != globalCfg.end() && !itPeerIp->second.empty() &&
        itAuthKey != globalCfg.end() && !itAuthKey->second.empty()) {
        m_sPeerIp = itPeerIp->second;
        m_nPeerPort = 18080;
        if (itPeerPort != globalCfg.end() && !itPeerPort->second.empty()) {
            m_nPeerPort = atoi(itPeerPort->second.c_str());
            if (m_nPeerPort <= 0) m_nPeerPort = 18080;
        }
        m_sSyncAuthKey = itAuthKey->second;
        m_bSyncEnabled.store(true);
        Infof("AuthManager HA session sync enabled from xweb config, peer=%s:%d", m_sPeerIp.c_str(), m_nPeerPort);
        return true;
    }

    // 2) 向后兼容：读取 xboard ha 配置
    std::vector<std::string> paths = {
        "/xbrother/app/xboard.v2/configs/xboard.json",
        "xboard.v2/configs/xboard.json"
    };
    CJsonObject cfgObj;
    for (auto &p : paths) {
        if (!cfgObj.ParseFile(p)) continue;
        CJsonObject haObj = cfgObj["ha"];
        bool enable = false;
        haObj.Get("enable", enable);
        if (!enable) break;
        haObj.Get("backup_ip", m_sPeerIp);
        // xweb 默认 server 端口 18080；如后续有配置，可扩展读取
        m_nPeerPort = 18080;
        haObj.Get("sync_auth_key", m_sSyncAuthKey);
        if (!m_sPeerIp.empty() && !m_sSyncAuthKey.empty()) {
            m_bSyncEnabled.store(true);
            Infof("AuthManager HA session sync enabled from xboard config, peer=%s:%d", m_sPeerIp.c_str(), m_nPeerPort);
        }
        break;
    }
    return m_bSyncEnabled.load();
}

void AuthManager::syncSessionToPeer(const string &op, const string &session, int timestamp, const string &account) {
    if (!isSyncEnabled()) return;
    if (session.empty()) return;
    try {
        nlohmann::json j;
        j["op"] = op;
        j["session"] = session;
        j["timestamp"] = timestamp;
        j["account"] = account;
        auto cli = cinatra::client_factory::instance().new_client();
        std::string url = "http://" + m_sPeerIp + ":" + std::to_string(m_nPeerPort) + "/api/v2/auth/sso/session_sync";
        cli->add_header("X-HA-Sync-Auth", m_sSyncAuthKey);
        auto resp = cli->post(url, j.dump(), 2);
        if (resp.status != 200) {
            Errorf("syncSessionToPeer failed status=%d", resp.status);
        }
        cli->close();
    } catch (const std::exception &e) {
        Errorf("syncSessionToPeer exception: %s", e.what());
    }
}

bool AuthManager::ApplySessionSync(const string &op, const string &session, int timestamp, const string &account,
                                   const string &authKey) {
    if (!isSyncEnabled()) {
        Errorf("ApplySessionSync isSyncEnabled failed");
        return false;
    }
    if (authKey != m_sSyncAuthKey) {
        Errorf("ApplySessionSync m_sSyncAuthKey: %s not match authKey: %s", m_sSyncAuthKey.c_str(), authKey.c_str());
        return false;
    }
    if (session.empty()) {
        Errorf("ApplySessionSync session is empty");
        return false;
    }
    std::lock_guard<std::mutex> lock(m_mt);
    if (op == "upsert") {
        std::pair<int, string> x;
        x.first = timestamp > 0 ? timestamp : time(NULL);
        x.second = account;
        m_mSessionMap[session] = x;
    } else if (op == "delete") {
        m_mSessionMap.erase(session);
    } else {
        Errorf("ApplySessionSync operate failed");
        return false;
    }
    cacheSession();
    return true;
}
