#include "xtsdb_api.h"
#include "config_param.h"
#include "spot_manager.h"
#include "data_process.h"
#include "common/log.h"

using namespace std;
using namespace xbrother;

void XtsdbInit(const string &confFile) {
    //初始化读取配置参数，使用配置参数初始化其他模块
    ConfigManager *config = ConfigManager::Instance();
    config->SetConfigPath(confFile);

    SpotManager::Instance();
    TsdbDataProcess::Instance();
    return;
}

bool XtsdbSetConfig(const TConfigParam &param) {
    //先获取当前配置，根据配置参数修改内容，一一对其他模块进行设置修改
    return ConfigManager::Instance()->SetConfig(param);
}

void XtsdbGetConfig(TConfigParam &param) {
    ConfigManager::Instance()->GetConfig(param);
}

bool XtsdbAddData(const std::list<TDataUnit> &datas) {
    if (ConfigManager::Instance()->IsStorageEnabled()) {
        if (!ConfigManager::Instance()->TfExist()) {
            Debugf("XtsdbAddData TfExist error");
            return false;
        }
        if (TsdbDataProcess::Instance()->InsertData(datas)) {
            return true;
        }
        Errorf("XtsdbAddData error");
    }
    return false;
}

bool XtsdbGetData(const TWebParam &param, std::map<std::string,std::vector<TDataUnit>> &datas) {
    return TsdbDataProcess::Instance()->SearchRecData(&param, datas);
}