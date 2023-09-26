#include "auth_manager.h"

#include <openssl/des.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <uuid/uuid.h>

#include <bitset>
#include <cstring>
#include <ctime>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>

#include "login_decry.h"

using namespace std;

AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {}

AuthManager::~AuthManager() {}

bool AuthManager::Init(const string &authFile) {
  m_sAuthFile = authFile;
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
    //增加解码
    //公钥
    bitset<64> g_key;
    bitset<48> g_subKeys[16];
    string publickey ="";
    bitset<64> gg(publickey);  //存储密钥比特流
    g_key = gg;
    Des_SetKey(g_key,g_subKeys);  //设置密码
    //临时对明文容错处理--前端修改后删除
    if (account != "admin") {
      string encrycode_account = account;
      string encrycode_password = password;
      account = remove(Des_Run(encrycode_account, -1,g_subKeys));
      password = remove(Des_Run(encrycode_password, -1,g_subKeys));
    }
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

// Login 使用host，account，password
// 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
bool AuthManager::Login(const string &host, const string &account,
                        const string &password, string &session) {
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
  for (auto &iter : m_mSessionMap) {
    if (now - iter.second.first > 3600) {
      // 超时
      delSessions.push_back(iter.first);
    }
  }
  for (auto &s : delSessions) {
    m_mSessionMap.erase(s);
  }
  std::pair<int, string> x;
  x.first = now;
  x.second = account;
  m_mSessionMap[session] = x;
  cacheSession();
  m_mt.unlock();

  return true;
}

bool AuthManager::cacheSession() {
  CJsonObject cacheObj;
  cacheObj.AddEmptySubArray("sessions");
  for (auto &iter : m_mSessionMap) {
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
  m_mt.lock();
  m_mSessionMap.erase(session);
  cacheSession();
  m_mt.unlock();
  return true;
}

bool AuthManager::ChangePassword(const string &cookie,
                                 const string &oldPassword,
                                 const string &newPassword) {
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
    return false;
  }
  // 更新时间戳
  m_mt.lock();
  x.first = time(NULL);
  m_mt.unlock();

  return true;
}
