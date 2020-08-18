#ifndef XWEB_CONFIG_H
#define XWEB_CONFIG_H
#include <string>
#include <unordered_map>
#include <Poco/JSON/Parser.h>

using namespace std;

class XwebConfig {
public:
    XwebConfig(const XwebConfig &) = delete;
    XwebConfig &operator=(const XwebConfig &) = delete;

    static XwebConfig* Instance() {
        if (m_pInstance != nullptr) {
            return m_pInstance;
        }
        m_pInstance = new XwebConfig();
        return m_pInstance;
    }
    void Init(const string &filePath);

    string GetString(const string &module, const string &key) const;

    bool GetModule(const string &module, unordered_map<string, string>& params);

  private:
    XwebConfig();
    ~XwebConfig();
    Poco::JSON::Parser parser_;

    static XwebConfig *m_pInstance;
    class CGarbo {
    public:
        ~CGarbo() {
            if (XwebConfig::m_pInstance != nullptr) {
                delete XwebConfig::m_pInstance;
                XwebConfig::m_pInstance = nullptr;
            }
        }
    };

};
#endif