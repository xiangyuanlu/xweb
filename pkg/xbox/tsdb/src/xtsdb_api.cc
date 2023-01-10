#include "tsdb/xtsdb_api.h"
#include "configParam.h"
#include "normal_data_part.h"
#include "SpotManager.h"
#include "normal_data_part.h"
#include "comp_data_part.h"

using namespace std;

E_ERROR_XTSDB XtsdbInit(string confFile) {
    //初始化读取配置参数，使用配置参数初始化其他模块
    ConfigManager *config = ConfigManager::Instance();
    config->SetConfig(confFile);

    SpotManager::Instance();
    NormalDataPart::Instance();
    CompDataPart::Instance();
}

E_ERROR_XTSDB XtsdbSetConfig(const TConfigParam &param) {
    //先获取当前配置，根据配置参数修改内容，一一对其他模块进行设置修改
    ConfigManager *config = ConfigManager::Instance();
    TConfigParam tParam;
    config->GetConfig(tParam);

    //在内存中暂存的最大时间(单位：s)
    if (tParam.iMaxRamTime != param.iMaxRamTime) {
        //修改缓存模块中缓存时间值
    }

    //在内存中暂存的数据最大空间
    if (tParam.iMaxRamSize != param.iMaxRamSize) {
        //修改缓存模块中缓存内存大小值
    }

    //page大小：普通文件每个测点数据页大小,大小必须为物理页的倍数
    if (tParam.iPageSize != param.iPageSize) {
        //修改缓存模块普通文件页大小
    }

    //持久化最大时间(单位：天)
    if (tParam.iMaxPersistenceTime != param.iMaxPersistenceTime) {
        //修改压缩模块检查线程，修改其中持久化时间
    }

    //持久化路径
    if (tParam.sPersistenceDir.compare(param.sPersistenceDir) != 0) {
        //修改缓存模块普通文件和压缩模块压缩文件路径，并复制到新路劲
    }
    return config->SetConfig(param);
}

E_ERROR_XTSDB XtsdbGetConfig(TConfigParam &param) {
    ConfigManager *config = ConfigManager::Instance();
    return config->GetConfig(param);
}

E_ERROR_XTSDB XtsdbAddData(const list<TDataUnit> &dataList, list<int> &errList) {
    return NormalDataPart::Instance()->InsertData(dataList, errList);
}

E_ERROR_XTSDB XtsdbGetData(const TWebParam &param, vector<TDataUnit> &dataVct) {
    //获取当前配置信息
    ConfigManager *config = ConfigManager::Instance();
    TConfigParam tParam;
    config->GetConfig(tParam);
    //TODO 检查查询时间参数,判断是否超出查询阀值
    //TODO 检查查询数量参数，判断是否超出查询阀值
    CompDataPart *compDataPart = CompDataPart::Instance();
    //停止普通文件转压缩文件线程工作，以防普通文件在查询时被删除
    compDataPart->ThreadPause();
    compDataPart->SearchRecData(&param, dataVct);
    NormalDataPart::Instance()->SearchRecData(&param, dataVct);
    compDataPart->ThreadRestart();
}