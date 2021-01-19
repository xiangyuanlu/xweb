#include <algorithm>
#include <iostream>
#include <time.h>

#include "common/json_config.h"
#include "common/shell.h"
#include "http/multipart_parser.h"
#include "server_config.h"
#include "cmdb/cmdb_manager.h"
#include "template/loadManage.h"

using namespace xbrother;

void driverQueryHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();

    CJsonObject reqParser(content);
    string query;
    reqParser.Get("s_context", query);

    S_Page page;
    if (!reqParser[XwebLabel::PAGE].Get(XwebLabel::NUMBER, page.number)) {
        page.number = 1;
    }
    if (!reqParser[XwebLabel::PAGE].Get(XwebLabel::SIZE, page.size)) {
        page.size = 10000;
    }

    auto cmdb = CmdbManager::Instance();
    std::list<S_Driver> drivers;
    bool err = cmdb->GetDrivers(query, page, drivers);
    if (!err) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::DRIVERS);
    for (auto d : drivers) {
        CJsonObject drv;
        drv.Set(XwebLabel::DEVICE_TYPE, d.m_sDeviceType);
        drv.Set(XwebLabel::BOARD_TYPE, d.m_sDeviceType);
        drv.Set(XwebLabel::DEVICE_INFO, d.m_sDeviceInfo);
        drv.Set(XwebLabel::PROTOCOL, d.m_sProtocol);
        drv.Set(XwebLabel::UP_TIME, d.m_iUpTime);
        drv.Set(XwebLabel::FILE_NAME, d.m_sFileName);
        drv.Set(XwebLabel::DEBUG_STATUS, d.m_iStatus);

        dataObj[XwebLabel::DRIVERS].Add(drv);
    }

    CJsonObject pageObj;
    pageObj.Set(XwebLabel::NUMBER, page.number);
    pageObj.Set(XwebLabel::SIZE, page.size);
    pageObj.Set(XwebLabel::TOTAL, page.total);

    dataObj.Set(XwebLabel::PAGE, pageObj);

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

bool moveToDriversPath(std::vector<string> &files, std::list<S_Driver> &drivers, const string &driverPath) {
    int file_cnt = files.size();
    auto iter = drivers.begin();
    for (int i = 0; i < file_cnt; i++) {
        string tmp1 = String::Replace(files[i], "(", "\\(");
        string tmp2 = String::Replace(tmp1, ")", "\\)");
        auto src = String::Replace(tmp2, " ", "\\ ");
        string drvFile = String::Replace((*iter).m_sDeviceType, ".", "_") + ".xlsx";
        string dst = driverPath + "/" + drvFile;
        string cmd = "mv " + src + " " + dst;
        auto r = system(cmd.c_str());
        if (r != 0) {
            Errorf("move fail, cmd:%s", cmd.c_str());
            return false;
        }
        iter++;
    }
    return true;
}

void driverImportHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();

    string oplog = "";
    CJsonObject respObj;
    if (req.method != "POST") { // 处理文件上传
        Errorf("driverImportHandler fail method != POST");
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        return;
    }

    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);

    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int) idx + strlen("boundary="));

    auto cmdb = CmdbManager::Instance();

    std::vector<string> files;
    std::list<S_Driver> drivers;

    //解析出驱动文件
    MultiPartParser multiPartParser(boundary);
    multiPartParser.bind(req.getBody().toString());
    for (int i = 0; i < multiPartParser.partCount(); i++) {
        PartParser *parser = multiPartParser.partParser(i);
        if (parser->fileName() == "") {
            continue;
        }
        string fpath = globalCfg.at("dir_driver_upload") + "/" + parser->fileName();
        file::writeContent(fpath, parser->content());

        auto x = loadManage::loadFile(fpath);
        if (!x) {
            Errorf("driverImportHandler loadManage load fail: %s", fpath.c_str());
            return;
        }

        baseInfo info = x->getBaseInfo();
        int readSpotCnt = x->getReadLineNum();

        CJsonObject attrObj;
        string name = info["company"] + "/" + info["type"] + "/" + info["model"];
        attrObj.Set(XwebLabel::READ_SPOT_CNT, readSpotCnt);
        attrObj.Set(XwebLabel::NAME, name);

        S_Driver drv;
        drv.m_sDeviceType = info[XwebLabel::BOARD_TYPE];

        drv.m_sDeviceInfo = name;
        if (info["group"] != "") {
            drv.m_sDeviceInfo = info["group"];
        }
        drv.m_sFileName = String::Replace(drv.m_sDeviceType, ".", "_") + ".xlsx";;
        drv.m_iUpTime = int(time(NULL));
        drv.m_sProtocol = info[XwebLabel::PROTOCOL];
        drv.m_iStatus = 0;

        drv.m_sAttributes = attrObj.ToString();

        files.push_back(fpath);
        drivers.push_back(drv);
        oplog += drv.m_sDeviceType + " ";
    }

    //将驱动文件拷贝到dir_drivers下
    if (!moveToDriversPath(files, drivers, globalCfg.at("dir_drivers"))) {
        Errorf("driverImportHandler moveToDriversPath fail");
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增", getClientIp(con), oplog, "失败");
        return;
    }
    if (!cmdb->UpdateDriverSpotsToJsonFile(drivers.front().m_sDeviceType)) {
        Errorf("driverImportHandler UpdateDriverSpots fail");
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增", getClientIp(con), oplog, "失败");
        return;
    }

    //将驱动更新到数据库里
    if (!cmdb->UpdateDriversToDb(drivers)) {
        Errorf("driverImportHandler UpdateDriversToDb fail");
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增", getClientIp(con), oplog, "失败");
        return;
    }

    CJsonObject dataObj;
    dataObj.Set(XwebLabel::TASK_ID, "");

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增", getClientIp(con), oplog, "成功");
}

void driverInfoHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;

    string &deviceType = req.args[XwebLabel::DEVICE_TYPE];
    auto cmdb = CmdbManager::Instance();

    std::list<S_Driver> drivers;
    cmdb->GetDriversByDeviceType(deviceType, drivers);
    if (drivers.size() != 1) {
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        return;
    }
    S_Driver &drv = drivers.front();
    CJsonObject dataObj;
    CJsonObject attrObj(drv.m_sAttributes);

    dataObj.Set(XwebLabel::DEVICE_TYPE, drv.m_sDeviceType);

    string name;
    attrObj.Get(XwebLabel::NAME, name);

    name = String::Strip(name, "/");
    dataObj.Set(XwebLabel::NAME, name);

    dataObj.Set(XwebLabel::DESC, drv.m_sDeviceInfo);
    dataObj.Set(XwebLabel::LIMIT_INTERVAL, 1000);
    dataObj.Set(XwebLabel::PROTOCOL, drv.m_sProtocol);

    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);

    string pPath = globalCfg["dir_protocol"] + "/" + drv.m_sProtocol + ".json";
    std::vector<string> vctTransfer;
    CJsonObject parser;
    if (parser.ParseFile(pPath) == false) {
        // 协议描述文件加载失败，填充默认transfer
        vctTransfer.push_back("DefaultTransfer");
    } else {
        int cnt = parser[XwebLabel::TRANSFER].GetArraySize();
        for (int i = 0; i < cnt; i++) {
            string temp;
            if (parser[XwebLabel::TRANSFER].Get(i, temp)) {
                vctTransfer.push_back(temp);
            }
        }
    }
    dataObj.AddEmptySubArray(XwebLabel::TRANSFER);
    for (auto &transfer : vctTransfer) {
        dataObj[XwebLabel::TRANSFER].Add(transfer);
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//[DELETE]/api/v2/driver/del?device_type=2.5.14.1.1.1.2&confirm=1
void driverDeleteHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;
    E_DRIVER_DELETE driverDelete;
    if (req.args["confirm"] == "1") {
        driverDelete = DRIVER_DELETE;
    } else {
        driverDelete = DRIVER_NOT_DELETE;
    }
    string deviceType = req.args[XwebLabel::DEVICE_TYPE];
    if (deviceType.size() == 0) {
        deviceType = req.args[XwebLabel::BOARD_TYPE];
    }
    CmdbManager *cmdb = CmdbManager::Instance();
    std::list<S_Device> devices;
    cmdb->GetDeviceListByDeviceType(deviceType, devices);
    //查不到设备，没关系，可以继续走下去
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::DEVICES);
    for (auto &device : devices) {
        CJsonObject obj;
        obj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
        obj.Set(XwebLabel::NAME, device.m_sName);
        obj.Set(XwebLabel::DEVICE_TYPE, device.m_sDeviceType);
        dataObj[XwebLabel::DEVICES].Add(obj);
    }

    if (driverDelete == DRIVER_NOT_DELETE) {
        dataObj.Set(XwebLabel::RESULT, 0);
    } else {
        // 先删除设备实例
        std::vector<string> vctResourceId;
        for (auto &device : devices) {
            vctResourceId.push_back(device.m_sResourceId);
        }

        if (!cmdb->DeleteDevices(vctResourceId)) {
            Errorf("driverDeleteHandler DeleteDevices fail");
        }

        // 再删除驱动
        if (!cmdb->RemoveDriver(deviceType)) {
            Errorf("driverDeleteHandler RemoveDriver fail");
            respObj.SetFail();
            resp.body = Slice(respObj.ToString());
            OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "删除", getClientIp(con), deviceType + " " + String::VectorToString(vctResourceId), "失败");
            return;
        }
        dataObj.Set(XwebLabel::RESULT, 1);
        OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "删除", getClientIp(con), deviceType + " " + String::VectorToString(vctResourceId), "成功");
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    resp.body = Slice(respObj.ToString());
}

void groupHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;

    std::list<S_Driver> drivers;
    auto cmdb = CmdbManager::Instance();
    cmdb->GetDrivers(drivers);

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::GROUPS);
    for (auto &driver : drivers) {
        CJsonObject group;
        group.Set(XwebLabel::DEVICE_TYPE, driver.m_sDeviceType);
        group.Set(XwebLabel::DESC, driver.m_sDeviceInfo);

        dataObj[XwebLabel::GROUPS].Add(group);
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = respObj.ToString();
}
