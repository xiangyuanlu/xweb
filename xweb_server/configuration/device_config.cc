#include <algorithm>
#include <iostream>
#include "server_config.h"
#include "cmdb/cmdb_manager.h"

using namespace xbrother;

// /api/v3/project/device/new
void newDeviceHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();

    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::DEVICES);
    E_ERROR err = CmdbManager::Instance()->NewDevices(content, dataObj[XwebLabel::DEVICES]);
    string firstDeviceRscId;
    dataObj[XwebLabel::DEVICES][0].Get(XwebLabel::RESOURCE_ID, firstDeviceRscId);
    int count = dataObj[XwebLabel::DEVICES].GetArraySize();
    string logString = firstDeviceRscId;
    if (count > 1) {
        logString += " 等 " + to_string(count) + " 个设备";
    }
    if (err != ERROR_NONE) {
        Errorf("newDeviceHandler fail");
        respObj.SetFail(ERROR_DB_WRITE_FAIL);

        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "新增设备", getClientIp(con), logString, "失败");
    } else {
        respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "新增设备", getClientIp(con), logString, "成功");
    }
    con.getResponse().body = Slice(respObj.ToString());
}

///api/v3/project/device/delete?resource_id=0_1,0_2
void deleteDeviceHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    string resource_id_arg = con.getRequest().getArg(XwebLabel::RESOURCE_ID);
    std::vector<string> vctResourceId;
    if (containString(resource_id_arg, ",")) {
         vctResourceId = splitString(resource_id_arg, ",");
    } else {
        vctResourceId.push_back(resource_id_arg);
    }

    if (CmdbManager::Instance()->DeleteDevices(vctResourceId) != ERROR_NONE) {
        Errorf("deleteDeviceHandler fail");
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "删除设备", getClientIp(con), resource_id_arg, "失败");
        respObj.SetFail(ERROR_DB_DELETE_FAIL);
    } else {
        respObj.SetSucceed();
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "删除设备", getClientIp(con), resource_id_arg, "成功");
    }
    con.getResponse().body = Slice(respObj.ToString());
}

//  [onPost]/api/v3/project/device/update
void updateDeviceHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject obj(content);
    string rescIds = "";
    for (int i = 0; i < obj[XwebLabel::DEVICES].GetArraySize(); i++) {
        string tmp;
        obj[XwebLabel::DEVICES][i].Get(XwebLabel::RESOURCE_ID, tmp);
        rescIds += tmp + " ";
    }
    if (CmdbManager::Instance()->UpdateDevices(content) != ERROR_NONE) {
        respObj.SetFail(ERROR_DB_WRITE_FAIL);
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", (content.find("virtual") == string::npos) ? "更改设备参数" : "设置虚拟设备", getClientIp(con), rescIds, "失败");
    } else {
        respObj.SetSucceed();
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", (content.find("virtual") == string::npos) ? "更改设备参数" : "设置虚拟设备", getClientIp(con), rescIds, "成功");
    }
    con.getResponse().body = Slice(respObj.ToString());
}

//  [GET]/api/v3/project/device/list?number=1&size=20
void getDeviceListHandler(const HttpConnPtr &con) {
    string number = con.getRequest().getArg(XwebLabel::NUMBER);
    string size = con.getRequest().getArg(XwebLabel::SIZE);

    CJsonObject respObj;
    std::list<S_Device> devices;

    S_Page page;
    if (number.size() != 0) {
        page.number = hexStringToInt(number);
    } else {
        page.number = 0;
    }
    if (size.size() != 0) {
        page.size = hexStringToInt(size);
    } else {
        page.size = 10000;//max device
    }
    if (CmdbManager::Instance()->GetDeviceListByPage(page, devices) != ERROR_NONE) {
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    CJsonObject dataObj, pageObj;
    respObj.AddEmptySubObject(XwebLabel::DATA);
    respObj[XwebLabel::DATA].AddEmptySubArray(XwebLabel::DEVICES);
    for (auto &device : devices) {
        CJsonObject deviceObj;
        deviceObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        deviceObj.Set(XwebLabel::CI_TYPE, "2");
        deviceObj.Set(XwebLabel::IS_COLLECT, device.m_iIsCollect);
        deviceObj.Set(XwebLabel::NAME, device.m_sName);
        deviceObj.Set(XwebLabel::DEVICE_TYPE, device.m_sDeviceType);
        deviceObj.Set(XwebLabel::PROTOCOL, device.m_sProtocol);
        deviceObj.Set(XwebLabel::TRANSFER, replaceString(device.m_sTransfer, "/dev/ttyS", "COM"));
        deviceObj.Set(XwebLabel::STATUS_RULE, device.m_sStatusRule);

        respObj[XwebLabel::DATA][XwebLabel::DEVICES].Add(deviceObj);
    }

    pageObj.Set(XwebLabel::NUMBER, page.number);
    pageObj.Set(XwebLabel::SIZE, page.size);
    pageObj.Set(XwebLabel::TOTAL, page.total);

    respObj[XwebLabel::DATA].Set(XwebLabel::PAGE, pageObj);

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//  [GET]/api/v3/project/device/info?resource_id=0_1
//从数据库里读取单个设备信息
void getDeviceInfoHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string resource_id = con.getRequest().getArg(XwebLabel::RESOURCE_ID);

    std::vector<string> vctResourceId;
    vctResourceId.push_back(resource_id);
    std::list<S_Device> devices;
    if (!CmdbManager::Instance()->GetDeviceListByResourceId(vctResourceId, devices)) {
        Errorf("getDeviceInfoHandler GetDeviceListByResourceId fail");
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    if (devices.size() > 0) {
        S_Device &device = devices.front();//vctDevice[0];
        dataObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        dataObj.Set(XwebLabel::DEVICE_TYPE, device.m_sDeviceType);
        dataObj.Set(XwebLabel::NAME, device.m_sName);
        dataObj.Set(XwebLabel::PROTOCOL, device.m_sProtocol);
        dataObj.Set(XwebLabel::TRANSFER, device.m_sTransfer);
        dataObj.Set(XwebLabel::IS_COLLECT, device.m_iIsCollect);
        dataObj.Set(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval);
        dataObj.Set(XwebLabel::STATUS_RULE, device.m_sStatusRule);
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

// [GET]/api/v3/project/device/status?resource_id=0_1
void getDevicesStatusHandler(const HttpConnPtr &con) {
    string ids = con.getRequest().getArg(XwebLabel::RESOURCE_ID);

    std::vector<string> vctResourceId;
    if (!containString(ids, ",")) {
        vctResourceId.push_back(ids);
    } else {
        std::vector<string> vctRescId = splitString(ids, ",");
        for (auto &rescId : vctRescId) {
            vctResourceId.push_back(rescId);
        }
    }

    CJsonObject respObj;
    std::list<S_Device> devices;
    if (!CmdbManager::Instance()->GetDeviceListByResourceId(vctResourceId, devices)) {
        Errorf("getDevicesStatusHandler GetDeviceListByResourceId fail");
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.AddEmptySubArray(XwebLabel::DATA);
    for (auto &device : devices) {
        CJsonObject statusObj;
        statusObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        statusObj.Set(XwebLabel::STATUS, device.m_iIsCollect);
        statusObj.Set(XwebLabel::TIMESTAMP, device.m_nTimeStamp);
        statusObj.Set(XwebLabel::REAL_VALUE, device.m_sRealValue);

        respObj[XwebLabel::DATA].Add(statusObj);
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//[POST]/api/v3/project/device/status/control
/*{
    "resource_id": ["0_101", "0_102"],
    "is_collect": 1
} * */
void updateDevicesStatusHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject parser(content);
    std::vector<string> vctResourceId;

    int size = parser[XwebLabel::RESOURCE_ID].GetArraySize();
    if (size == 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    string rescIds = "";
    for (int i = 0; i < size; i++) {
        string tmp;
        parser[XwebLabel::RESOURCE_ID].Get(i, tmp);
        vctResourceId.push_back(tmp);

        rescIds += tmp;
        if (i != size - 1) {
            rescIds += ",";
        }
    }

    int is_collect;
    if (!parser.Get(XwebLabel::IS_COLLECT, is_collect)) {
        Errorf("updateDevicesStatusHandler get none is_collect");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (CmdbManager::Instance()->UpdateDevicesStatus(vctResourceId, is_collect) != ERROR_NONE) {
        Errorf("UpdateDevicesStatus fail");
        respObj.SetFail(ERROR_DB_DELETE_FAIL);
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "更改设备状态", getClientIp(con), rescIds, "失败", "");
    } else {
        OpLog::Instance()->writeOpLog("admin", "设备管理->设备", "更改设备状态", getClientIp(con), rescIds, "成功", "");
        respObj.SetSucceed();
    }
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

// [GET]/api/v3/project/device/children?resource_id=0_1
void getDeviceSpotListInfoHandler(const HttpConnPtr &con) {
    string resource_id = con.getRequest().getArg(XwebLabel::RESOURCE_ID);
    std::vector<S_DeviceSpot> vctDeviceSpot;
    CJsonObject respObj;
    respObj.AddEmptySubArray(XwebLabel::DATA);

    string device_type;
    if (CmdbManager::Instance()->FindDeviceTypeByResourceId(resource_id, device_type) != ERROR_NONE) {
        Errorf("getDeviceSpotListInfoHandler cannot find device type");
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //直接取设备json文件的地址，解析，发送
    string path = CmdbManager::Instance()->GetCmdbJsonDriverPath(device_type);
    if (!respObj.BindFile(path)) {
        Errorf("getDeviceSpotListInfoHandler bind %s fail", path.c_str());
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    int spot_size = respObj[XwebLabel::DATA].GetArraySize();

    //提取CJsonObject，添加到数组中
    string map_ids;
    for (int i = 0; i < spot_size; i++) {
        respObj[XwebLabel::DATA][i].Get(XwebLabel::MAP_IDS, map_ids);
        respObj[XwebLabel::DATA][i].Set(XwebLabel::RESOURCE_ID, resource_id + "_" + map_ids);//将resource id和spotid进行拼接
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//[GET]/api/v3/project/device/children/status?resource_id=0_1
//getDeviceSpotListStatusHandler 根据设备resource id，获取设备所有测点状态列表，
void getDeviceSpotListStatusHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string resource_id = con.getRequest().getArg(XwebLabel::RESOURCE_ID);
    if (resource_id.size() == 0) {
        Errorf("getDeviceSpotListStatusHandler resource_id.size() == 0");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.AddEmptySubArray(XwebLabel::DATA);
    if (CmdbManager::Instance()->GetDeviceSpotsStatus(resource_id, respObj[XwebLabel::DATA]) != ERROR_NONE) {
        respObj.SetFail(ERROR_XBOARD_RESP_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        Errorf("getDeviceSpotListStatusHandler Fail");
        return;
    }
    if (respObj[XwebLabel::DATA].GetArraySize() == 0) { //获取到的测点个数为0
        Errorf("get no useful spot status");
        respObj.SetFail(ERROR_DB_READ_FAIL);
    } else {
        respObj.SetSucceed();
    }
    con.getResponse().body = Slice(respObj.ToString());
}

//该接口目前暂时不启用，[POST]/api/v3/project/device/spots/status
/*{
    "spot_ids": [
        "0_101_1_1_0",
        "0_101_2_1_0"
    ]
}*/
//getDeviceSpotStatusHandler 根据测点列表获取测点状态
void getDeviceSpotStatusHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject parser(content);
    int arrayLen = parser[XwebLabel::SPOT_IDS].GetArraySize();
    string resource_id;
    std::vector<string> vctSpotId;
    for (int i = 0; i < arrayLen; i++) {
        string spot_id;
        parser[XwebLabel::SPOT_IDS][i].Get(i, spot_id);
        vctSpotId.push_back(spot_id);
        std::vector<string> vctString = splitString(spot_id, "_");
        if (vctString.size() < 2) {
            Errorf("getDeviceSpotStatusHandler spot_id %s wrong", spot_id.c_str());
        }
        resource_id = vctString[0] + "_" + vctString[1];
    }

    //先读取设备下所有测点状态
    CJsonObject spotStatusArray;
    spotStatusArray.AddEmptySubArray("spot_status");
    if (CmdbManager::Instance()->GetDeviceSpotsStatus(resource_id, spotStatusArray["spot_status"]) != ERROR_NONE) {
        Errorf("getDeviceSpotStatusHandlercannot get spot status");
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //再根据spot id列表，找到对应的状态
    CJsonObject retStatusArray;
    retStatusArray.AddEmptySubArray("status");
    for (auto &spotid : vctSpotId) {
        int size = spotStatusArray["spot_status"].GetArraySize();
        for (int i = 0; i < size; i++) {
            string arrayString;
            if (spotStatusArray["spot_status"].Get(i, arrayString)) {
                CJsonObject parser(arrayString);
                string rescId;
                if (!parser.Get(XwebLabel::RESOURCE_ID, rescId)) {
                    continue;
                }
                if (rescId == spotid) {
                    retStatusArray["status"].Add(parser);
                }
            }
        }
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, retStatusArray["status"]);
    con.getResponse().body = Slice(respObj.ToString());
}

//[GET]/api/v3/xboard/device/list
//getDeviceListFromXboardHandler
void getDeviceListFromXboardHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    std::list<S_Device> devices;

    if (CmdbManager::Instance()->GetDeviceList(devices) != ERROR_NONE) {
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.AddEmptySubArray(XwebLabel::BOARDS);
    for (auto device : devices) {
        CJsonObject deviceObj;
        deviceObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        deviceObj.Set(XwebLabel::NAME, device.m_sName);
        deviceObj.Set(XwebLabel::BOARD_TYPE, device.m_sDeviceType);
        deviceObj.Set(XwebLabel::IS_COLLECT, device.m_iIsCollect);

        CJsonObject parser(device.m_sAttributes);
        int interval;
        if (parser.Get(XwebLabel::LIMIT_INTERVAL, interval)) {
            deviceObj.Set(XwebLabel::LIMIT_INTERVAL, interval);
        } else {
            deviceObj.Set(XwebLabel::LIMIT_INTERVAL, 1000);
        }

        deviceObj.Set(XwebLabel::PROTOCOL, device.m_sProtocol);
        deviceObj.Set(XwebLabel::TRANSFER, device.m_sTransfer);
        deviceObj.Set(XwebLabel::STATUS_RULE, device.m_sStatusRule);

        respObj[XwebLabel::BOARDS].Add(deviceObj);
    }

    con.getResponse().body = Slice(respObj.ToString());
}

//[GET]/api/v3/xboard/device/info?resource_id=0_1
//getDeviceInfoFromXboardHandler 依据规格，只支持单个查询
void getDeviceInfoFromXboardHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string resource_id = con.getRequest().getArg(XwebLabel::RESOURCE_ID);

    std::vector<string> vctResourceId;
    vctResourceId.push_back(resource_id);
    std::list<S_Device> devices;
    if (!CmdbManager::Instance()->GetDeviceListByResourceId(vctResourceId, devices)) {
        Errorf("getDeviceInfoFromXboardHandler GetDeviceListByResourceId fail");
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (devices.size() > 0) {
        S_Device device = devices.front();//[0];
        respObj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        respObj.Set(XwebLabel::NAME, device.m_sName);
        respObj.Set(XwebLabel::BOARD_TYPE, device.m_sDeviceType);
        respObj.Set(XwebLabel::PROTOCOL, device.m_sProtocol);
        respObj.Set(XwebLabel::IS_COLLECT, device.m_iIsCollect);
        respObj.Set(XwebLabel::LIMIT_INTERVAL, device.m_iLimitInterval);
        respObj.Set(XwebLabel::STATUS_RULE, device.m_sStatusRule);

        respObj.Set(XwebLabel::TRANSFER, device.m_sTransfer);
    }

    con.getResponse().body = Slice(respObj.ToString());
}

//[POST]/api/v3/project/device/spot/control
/*
 * {
    "resource_id": "0_101_3_1_0",
    "value": "24"
}*/
void spotCtrlHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject parser(content);
    string resource_id;
    string value;
    parser.Get(XwebLabel::RESOURCE_ID, resource_id);
    parser.Get(XwebLabel::VALUE, value);

    string err_code;
    string err_msg;
    CmdbManager::Instance()->ControlSpotStatus(resource_id, value, err_code, err_msg);
    respObj.SetFail(err_code, err_msg);
    con.getResponse().body = Slice(respObj.ToString());
}

// [GET?]/api/v3/project/device/test?resource_id=0_1
//deviceTestHandler 测试连接
void deviceConnectionTestHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string resource_id = con.getRequest().getArg(XwebLabel::RESOURCE_ID);

    string respString;
    if (CmdbManager::Instance()->DeviceConnectionTest(resource_id, respString) != ERROR_NONE) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    con.getResponse().body = Slice(respString);
}

// [POST]/xcmdb.Cmdb/ListGetLocalResources
void getLocalResourcesHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject parser(content);
    string token;
    string type;
    bool isAsync = false;
    parser.Get("token", token);
    parser.Get("type", type);
    if (type == "async") {
        isAsync = true;
    } else {
        isAsync = false;
    }

    string retString;
    if (CmdbManager::Instance()->GetLocalResource(retString, isAsync, token) != ERROR_NONE) {
        con.getResponse().body = Slice("");
        return;
    }
    con.getResponse().body = Slice(retString);
}

void deviceCountHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int deviceCnt = 0;
    if (CmdbManager::Instance()->GetDeviceCount(deviceCnt) != ERROR_NONE) {
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.AddEmptySubObject(XwebLabel::DATA);
    respObj[XwebLabel::DATA].Set(XwebLabel::COUNT, deviceCnt);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void spotCountHandler(const HttpConnPtr &con) {
    std::list<S_Device> devices;
    CJsonObject respObj;
    if (CmdbManager::Instance()->GetDeviceList(devices) != ERROR_NONE) {
        respObj.SetFail(ERROR_DB_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    int count = devices.size();
    int spotCnt = 0;
    //for (int i = 0; i < count; i++) {
    for (auto &device : devices) {
        int n = 0;
        if (CmdbManager::Instance()->GetReadSpotCntByDeviceTypeFromDriverTable(device.m_sDeviceType, n) == ERROR_NONE) {
            spotCnt += n;
        }
    }
    respObj.AddEmptySubObject(XwebLabel::DATA);
    respObj[XwebLabel::DATA].Set(XwebLabel::COUNT, spotCnt);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//获取指定测点状态 guanty
void getSpotStatusValuesHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    string resourceId;
    if (!reqContentParser.Get("resource_id", resourceId)) {
        Errorf("getSpotStatusValuesHandler, not found resource_id");
        setResponse(con, HTTP_BAD_REQUEST, "resource_id null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //post to xboard
    respObj.AddEmptySubArray(XwebLabel::DATA);

    if (CmdbManager::Instance()->GetSpotStatus(resourceId, content, respObj[XwebLabel::DATA]) != ERROR_NONE) {
        respObj.SetFail(ERROR_XBOARD_RESP_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (respObj[XwebLabel::DATA].GetArraySize() == 0) {
        //获取到的测点个数为0
        Errorf("get no useful spot status");
        respObj.SetFail(ERROR_DB_READ_FAIL);
    } else {
        respObj.SetSucceed();
    }
    con.getResponse().body = Slice(respObj.ToString());
}

//[POST] /api/v3/project/xnorth/refresh
void xnorthRefreshHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    //CmdbManager::Instance()->RefreshXnorth();
    system("killall xbroker.lite");
    OpLog::Instance()->writeOpLog("admin", "工程配置->北向连接", "更新", getClientIp(con), "刷新连接", "成功", "");
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}


