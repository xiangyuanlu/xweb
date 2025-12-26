#pragma once

#include <string>
#include <unordered_map>
#include <mutex>
using namespace std;
class JsonConfig {
public:
    static JsonConfig* Inst () {
        if (m_inst == nullptr) {
            m_mutex.lock();
            if (m_inst == nullptr) {
                m_inst = new JsonConfig();
            }
            m_mutex.unlock();
        }
        return m_inst;
    }

    void SetPath(const string &path);

    bool GetModule(const string &module_key, unordered_map<string, string>& params);

    bool SetModule(const string &module_key, const std::string& key, const std::string& value);

    bool GetValue(const string &module_key, const string &key, string &value);

private:
    static JsonConfig *m_inst;
    static mutex m_mutex;
    JsonConfig(){
    }
    ~JsonConfig();

    string m_sConfigPath;
};