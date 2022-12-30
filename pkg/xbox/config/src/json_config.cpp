#include <iostream>
#include "common/json_config.h"
#include "common/CJsonObject.h"
#include "common/log.h"

JsonConfig *JsonConfig::m_inst = nullptr;
mutex JsonConfig::m_mutex;
void JsonConfig::SetPath(const string &path) {
    m_sConfigPath = path;
}

bool JsonConfig::GetModule(const string &module_key, unordered_map<string, string>& params) {
    CJsonObject root_obj;
    if (!root_obj.ParseFile(m_sConfigPath)) {
        Errorf("JsonConfig parse json fail:%s", m_sConfigPath.c_str());
        return false;
    }
    CJsonObject module_obj;
    if (!root_obj.Get(module_key, module_obj)) {
        Errorf("JsonConfig get module fail:%s", module_key.c_str());
        return false;
    }
    list<string> key_list = module_obj.GetKeyList();
    for (string &key : key_list) {
        params[key] = module_obj(key);
    }
    return true;
}

bool JsonConfig::GetValue(const string &module_key, const string &key, string &value) {
    CJsonObject root_obj;
    if (!root_obj.ParseFile(m_sConfigPath)) {
        Errorf("JsonConfig parse json fail:%s", m_sConfigPath.c_str());
        return false;
    }
    CJsonObject module_obj;
    if (!root_obj.Get(module_key, module_obj)) {
        Errorf("JsonConfig get module fail:%s", module_key.c_str());
        return false;
    }
    if (module_obj.IsNull(key)) {
        Errorf("module(%s) not contain %s", module_key.c_str(), key.c_str());
        return false;
    }

    value = module_obj(key);
    return true;
}
