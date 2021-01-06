#include <stdio.h>
#include <iostream>
#include <map>
//#include <uuid/uuid.h>
#include <linux/uuid.h>
#include "auth_manager.h"

using namespace std;

AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {
}

AuthManager::~AuthManager() {
}

E_ERROR AuthManager::Init(const string &authFile) {
    m_sAuthFile = authFile;
    CJsonObject authObj;
    if (!authObj.BindFile(authFile)) {
        return ERROR_READ_FAIL;
    }

    CJsonObject usersObj = authObj["users"];
    if (!usersObj.IsArray()) {
        return ERROR_READ_FAIL;
    }

    for (int i = 0; i < usersObj.GetArraySize(); i++) {
        string account;
        string password;
        usersObj[i].Get("account", account);
        usersObj[i].Get("password", password);
        m_mAccountMap[account] = password;
    }

    CJsonObject cacheObj;
    if (!cacheObj.BindFile("/tmp/auth_cache.json")) {
        return ERROR_NONE;
    }

    if (!cacheObj["sessions"].IsArray()) {
        return ERROR_NONE;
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

    return ERROR_NONE;
}

// Login 使用host，account，password 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
E_ERROR AuthManager::Login(const string &host, const string &account, const string &password, string &session) {
    m_mt.lock();
    auto passwd = m_mAccountMap[account];
    m_mt.unlock();
    if (passwd != password) {
        return ERROR_AUTH_FAILED;
    }
    genUUID(session);
    m_mt.lock();
    // 每次登陆，先扫描一次，清理掉过期的session
    int now = time(NULL);
    std::vector<string> delSessions;
    for (auto &iter:m_mSessionMap) {
        if (now - iter.second.first > 3600) {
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
    cacheSession();
    m_mt.unlock();

    return ERROR_NONE;
}

E_ERROR AuthManager::cacheSession() {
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
    return ERROR_NONE;
}


E_ERROR AuthManager::Logout(const string &session) {
    m_mt.lock();
    m_mSessionMap.erase(session);
    cacheSession();
    m_mt.unlock();
    return ERROR_NONE;
}

E_ERROR AuthManager::ChangePassword(const string &cookie, const string &oldPassword, const string &newPassword) {
    map<string, string> cookieMap;
    StringToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    auto username = x.second;

    CJsonObject authObj;
    if (!authObj.BindFile(m_sAuthFile)) {
        return ERROR_READ_FAIL;
    }

    CJsonObject &usersObj = authObj["users"];
    if (!usersObj.IsArray()) {
        return ERROR_READ_FAIL;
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
            return ERROR_CHANGE_PASSWORD_FAILED;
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
        return ERROR_CHANGE_PASSWORD_FAILED;
    }
    return ERROR_NONE;
}

E_ERROR AuthManager::CheckAuth(const string &ip, const string &cookie) {
    map<string, string> cookieMap;
    StringToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    if (x.first == 0) {
        // 未登录过
        return ERROR_AUTH_UNAUTHORIZED;
    }

    if (time(NULL) - x.first > 3600) {
        //登录超时
        return ERROR_AUTH_UNAUTHORIZED;
    }
    // 更新时间戳
    m_mt.lock();
    x.first = time(NULL);
    m_mt.unlock();

    return ERROR_NONE;
}
