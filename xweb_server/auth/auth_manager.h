#ifndef XWEB_AUTH_H
#define XWEB_AUTH_H

#include <vector>
#include <mutex>
#include <unordered_map>
#include "../utils.h"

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

    E_ERROR Init(const string &authFile);

    E_ERROR Login(const string &host, const string &account, const string &password, string &session);

    E_ERROR Logout(const string &session);

    E_ERROR CheckAuth(const string &ip, const string &cookie);

    E_ERROR ChangePassword(const string &session, const string &oldPassword, const string &newPassword);

private:
    E_ERROR cacheSession();

private:
    AuthManager();

    ~AuthManager();

    static AuthManager *m_pAuth;
    string m_sAuthFile;
    std::mutex m_mt;
    unordered_map<string, string> m_mAccountMap;
    unordered_map<string, std::pair<int, string>> m_mSessionMap;
};

#endif
