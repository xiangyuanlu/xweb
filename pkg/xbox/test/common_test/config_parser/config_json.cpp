#pragma once

#include <iostream>
#include <mutex>

#include "common/CJsonObject.h"
#include "common/file.h"
//#include "eeprom/eeprom.h"
#include "config_json.h"

XConfigJson *XConfigJson::m_pInst = nullptr;

XConfigJson::XConfigJson() {
    Init();
}

void XConfigJson::Init() {
    if (!File::Exist("config/config.json")) {
        cout << "config file not exist" << endl;
        return;
    }
    if (!m_jsonObjRoot.ParseFile("config/config.json")) {
        cout << "parse config.json fail" << endl;
        return;
    }
}

bool XConfigJson::GetConfigSpdLogger(T_ConfigSpdLogger &config) {
    CJsonObject config_obj;
    if (!m_jsonObjRoot.Get("spdlog", config_obj)) {
        cout << "spdlog not exist" << endl;
        return false;
    }

    bool ret = config_obj.Get("log_level", config.iLevel);
    ret &= config_obj.Get("log_path", config.sPath);
    ret &= config_obj.Get("log_files", config.iFileCnt);
    ret &= config_obj.Get("log_max_size", config.iFileMaxSize);
    ret &= config_obj.Get("console", config.bConsole);

    return ret;
}
