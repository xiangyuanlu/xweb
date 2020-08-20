#include <fstream>
#include "cmdb_manager.h"

#include "Poco/Data/Statement.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "template/loadManage.h"

#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/Net/HTTPClientSession.h"

using namespace xbrother;
using namespace Poco::Data::Keywords;
using Poco::Data::Session;

using namespace std;
using namespace Poco;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPResponse;
using Poco::Net::HTTPClientSession;

CmdbManager *CmdbManager::m_pCmdb = nullptr;

CmdbManager::CmdbManager() {
    Poco::Data::SQLite::Connector::registerConnector();
    m_pShm = nullptr;
    initXnorthShm();
}

CmdbManager::~CmdbManager() {
    Poco::Data::SQLite::Connector::unregisterConnector();
}

E_ERROR CmdbManager::InitDb(const string &dbDir) {
    m_dbFile = dbDir + "/" + "cmdb.db";
    SetCmdbDir(dbDir);

    auto err = initDB();
    if (err != ERROR_NONE) {
        return err;
    }
    return initDrivers();
}

E_ERROR CmdbManager::initDB() {
    try {
        Poco::Data::SQLite::Connector::registerConnector();
        Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            Errorf("CmdbManager::Init connect timeout");
            return ERROR_CONNECT_TIMEOUT;
        }
        tmp.setConnectionTimeout(5);
        if (!tmp.isConnected()) {
            Errorf("CmdbManager::Init is not connect");
            return ERROR_CONNECT_FAIL;
        }

        // 设备表
        tmp << "CREATE TABLE IF NOT EXISTS versions ("
               "category varchar(32) PRIMARY KEY,"
               "version smallint(6) NOT NULL DEFAULT 0"
               ")", now;

        // 设备表
        tmp << "CREATE TABLE IF NOT EXISTS devices ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT ,"
               "resource_id varchar(32) NOT NULL DEFAULT '',"
               "name varchar(128) NOT NULL DEFAULT '',"
               "device_type varchar(48) NOT NULL DEFAULT '',"
               "is_collect smallint(2) NOT NULL DEFAULT 0,"
               "protocol varchar(128) NOT NULL DEFAULT '',"
               "transfer varchar(128) NOT NULL DEFAULT '',"
               "attributes text NOT NULL DEFAULT '{}' ,"
               "version int(11) NOT NULL DEFAULT 0,"
               "deleted smallint(6) NOT NULL DEFAULT 1"
               ")", now;
        tmp << "CREATE INDEX IF NOT EXISTS device_index ON devices(resource_id)", now;

        // 驱动信息缓存
        tmp << "CREATE TABLE IF NOT EXISTS drivers ("
               "device_type varchar(32) PRIMARY KEY,"
               "device_info varchar(128) NOT NULL DEFAULT '',"
               "protocol varchar(64) NOT NULL DEFAULT '',"
               "up_time int(11) NOT NULL DEFAULT 0,"
               "file_name varchar(64) NOT NULL DEFAULT '',"
               "status int(11) NOT NULL DEFAULT 0,"
               "attributes text NOT NULL DEFAULT '{}',"
               "deleted smallint(6) NOT NULL DEFAULT 1"
               ")", now;
        tmp << "CREATE INDEX IF NOT EXISTS driver_index ON drivers(device_type)", now;
    } catch (const std::exception &e) {
        Errorf("CmdbManager::Init %s", e.what());
        return ERROR_WRITE_FAIL;
    }

    return ERROR_NONE;
}

void CmdbManager::SetCmdbDir(const string &dir) {
    m_sCmdbDir = dir;
    m_sDriverJsonDir = m_sCmdbDir + "/json_drivers/";
    if (!CanAccess(m_sDriverJsonDir)) {
        mkdir(m_sDriverJsonDir);
    }
}

string CmdbManager::GetCmdbJsonDriverPath(const string &device_type) {
    return m_sDriverJsonDir + device_type + ".json";
}

E_ERROR CmdbManager::SetXboardAddr(const string &param) {
    parseAddr(param, m_sXboardIp, m_iXboardPort);
    return ERROR_NONE;
}

E_ERROR CmdbManager::SetXbrokerAddr(const string &param) {
    parseAddr(param, m_sXbrokerIp, m_iXbrokerPort);
    return ERROR_NONE;
}

E_ERROR CmdbManager::SetXnorthAddr(const string &param) {
    parseAddr(param, m_sXnorthIp, m_iXnorthPort);
    return ERROR_NONE;
}

void CmdbManager::notifyToXboard(HTTP_METHOD method, const string &uri, const string &data) {
    auto fn = [=]() {

        string mtd = "POST";
        switch (method) {
            case HTTP_GET:
                mtd = "GET";
                break;
            case HTTP_POST:
                mtd = "POST";
                break;
            case HTTP_PUT:
                mtd = "PUT";
                break;
            case HTTP_DELETE:
                mtd = "DELETE";
                break;

        }
        HTTPClientSession s(m_sXboardIp, m_iXboardPort);

        HTTPRequest request(mtd, uri);
        request.setContentLength((int) data.length());
        s.sendRequest(request) << data;

        HTTPResponse response;
        std::istream &rs = s.receiveResponse(response);
        if (response.getStatus() != 200) {
            Errorf("notifyToXboard delete fail");
        }
    };
    thread t1(fn);
    t1.detach();

}

void CmdbManager::notifyToXbroker(HTTP_METHOD method, const string &uri, const string &data) {
    auto fn = [=]() {
        httpClient client(m_sXbrokerIp, m_iXbrokerPort, 3000);
        HttpRequest &req = client.GetRequest();
        if (data.size() == 0) {
            CJsonObject obj;
            req.body = obj.ToString();
        } else {
            req.body = data;
        }
        if (method == HTTP_POST) {
            client.POST(uri, req);
            auto &resp = client.POST(uri, req);
            if (resp.status != 200) {
                Errorf("notifyToXbroker post fail:%d", resp.status);
            }
            return;
        } else if (method == HTTP_DELETE) {
            client.DELETE(uri, req);
            auto &resp = client.DELETE(uri, req);
            if (resp.status != 200) {
                Errorf("notifyToXbroker delete fail");
            }
            return;
        }
    };
    thread t(fn);
    t.detach();
}

void CmdbManager::notifyToXnorth(HTTP_METHOD method, const string &uri, const string &data) {
    auto fn = [=]() {
        string mtd = "POST";
        switch (method) {
            case HTTP_GET:
                mtd = "GET";
                break;
            case HTTP_POST:
                mtd = "POST";
                break;
            case HTTP_PUT:
                mtd = "PUT";
                break;
            case HTTP_DELETE:
                mtd = "DELETE";
                break;

        }
        HTTPClientSession s(m_sXnorthIp, m_iXnorthPort);

        HTTPRequest request(mtd, uri);
        request.setContentLength((int) data.length());
        s.sendRequest(request) << data;

        HTTPResponse response;
        std::istream &rs = s.receiveResponse(response);
        if (response.getStatus() != 200) {
            Errorf("notifyToXnorth delete fail");
        }
    };
    thread t(fn);
    t.detach();
}

void CmdbManager::initXnorthShm() {
    m_sShmNameXnorth = "xnorth";
    m_pShm = GetShm(m_sShmNameXnorth);
    if (m_pShm == nullptr) {
        Errorf("GetShm fail");
        return;
    }

    m_pShm->SetOption("/dev/shm/", 1, SHM_BUF_DEFAULT_SIZE);
    if (m_pShm->Open() < 0) {
        Errorf("shm open fail");
        return;
    }
    m_pShm->AddRemotePort(101);
    m_pShm->Clear();
    m_pShm->SetThreshold(100, 5 * 1000);
}

void CmdbManager::writeXnorthShm(const string &data, string token) {
    token += "\r\n" + data;
    if (m_pShm == nullptr) {
        return;
    }
    m_pShm->Push(token.c_str(), token.size());
}

//初始化protocols.json 索引文件
E_ERROR CmdbManager::InitProtocolsJsonFile(const string &protoDir, const string &protoFileName) {
    if (protoDir.size() == 0 || protoFileName.size() == 0) {
        Errorf("protoDir or protoFileName empty.");
        return ERROR_PARAM_ERROR;
    }
    //xweb启动时 检查是否有protocols.json的索引文件 没有就创建
    CJsonObject obj;
    std::list<S_Proto> protocols;
    if (!obj.BindFile(protoFileName)) {
        Errorf("protocol file not exist");
        //0--遍历目录下所有的json文件
        std::vector<string> files;
        ScanDir(protoDir.c_str(), files);
        for (auto file: files) {
            ReadProtoFile(file, protoFileName, protocols);
        }
        int isize = protocols.size();
        //1--将解析出json文件的内容保存到protocols.json索引文件中
        obj.AddEmptySubArray(XwebLabel::PROTOCOLS);
        for (auto &proto : protocols) {
            CJsonObject tmpobj;
            tmpobj.Set(XwebLabel::NAME, proto.m_sName);
            tmpobj.Set(XwebLabel::DESC, proto.m_sDesc);
            tmpobj.Set(XwebLabel::AGENT, proto.m_sAgent);
            tmpobj.Set(XwebLabel::VERSION, proto.m_sVersion);
            tmpobj.Set(XwebLabel::UPDATE_AT, proto.m_iUpdatedAt);
            tmpobj.Set(XwebLabel::BUILTIN, proto.m_iBuiltin);
            obj[XwebLabel::PROTOCOLS].Add(tmpobj);
        }
        if (!obj.SaveFile(protoFileName)) {
            Errorf("SaveFile error,file:%s", protoFileName.c_str());
        }
    }
    return ERROR_NONE;
}

//删除 protocols.json 索引文件 数组元素的一个元素
E_ERROR CmdbManager::DelProtocolsJsonFile(const string &protoFileName, const string &protoName) {
    CJsonObject obj;
    if (!obj.BindFile(protoFileName)) {
        Errorf("protocol file is invalid!");
        return ERROR_AUTH_FAILED;
    }
    CJsonObject protoObj = obj["protocols"];
    if (!protoObj.IsArray()) {
        return ERROR_READ_FAIL;
    }

    CJsonObject protos;
    protos.AddEmptySubArray(XwebLabel::PROTOCOLS);
    for (int i = 0; i < protoObj.GetArraySize(); i++) {
        string name;
        int builtin;
        protoObj[i].Get("name", name);
        protoObj[i].Get("builtin", builtin);
        if (name == protoName && builtin == 0) {
            Errorf("protocol delete success");
            continue;
        } else {
            protos[XwebLabel::PROTOCOLS].Add(protoObj[i]);
        }
    }

    if (!protos.SaveFile(protoFileName)) {
        Errorf("SaveFile error");
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

//删除protocol文件夹下的真正的协议文件
E_ERROR CmdbManager::RemoveProtoFile(const string &protoFilePath, string &protoName) {
    string path = protoFilePath + "/" + protoName + ".json";
    if (CanAccess(path)) {
        writeSystemCmdWithoutResult("rm " + path);
    } else {
        Errorf("CanAccess error,path:%s", path.c_str());
        return ERROR_READ_FAIL;
    }
    return ERROR_NONE;
}

//读取protocol文件夹下的真正的协议文件 并保存到 fileName 索引的协议文件
E_ERROR CmdbManager::ReadProtoFile(const string &protoFilePath, const string &fileName, std::list<S_Proto> &protocols) {
    std::size_t foundJson = protoFilePath.find(".json");
    if (foundJson == string::npos) {
        Errorf("file:%s,is not json file.", protoFilePath.c_str());
        return ERROR_READ_FAIL;
    }
    CJsonObject proto;
    if (!proto.BindFile(protoFilePath)) {
        Errorf("protocol file:%s, not exist", protoFilePath.c_str());
        return ERROR_READ_FAIL;
    }
    S_Proto stProto;
    proto.Get("protocol", stProto.m_sName);
    proto.Get("description", stProto.m_sDesc);
    proto.Get("version", stProto.m_sVersion);
    proto.Get("agent", stProto.m_sAgent);
    stProto.m_iUpdatedAt = GetSystemTimeCount();
    if (stProto.m_sName == "santak" || stProto.m_sName == "lecs" || stProto.m_sName == "modbusASCII" || stProto.m_sName == "modbusRTU" || stProto.m_sName == "modbusTCP" ||
        stProto.m_sName == "rainbowC02") {
        stProto.m_iBuiltin = 1;
    } else {
        stProto.m_iBuiltin = 0;
    }
    protocols.push_back(stProto);

    return ERROR_NONE;
}

//删除 agents.json 索引文件 数组元素的一个元素
E_ERROR CmdbManager::DelAgentsJsonFile(const string &agentsFileName, const string &agentName, string &delName) {
    CJsonObject obj;
    if (!obj.BindFile(agentsFileName)) {
        Errorf("agents file is invalid!");
        return ERROR_AUTH_FAILED;
    }
    CJsonObject agentObj = obj["agents"];
    if (!agentObj.IsArray()) {
        return ERROR_READ_FAIL;
    }

    CJsonObject agents;
    agents.AddEmptySubArray(XwebLabel::AGENTS);
    for (int i = 0; i < agentObj.GetArraySize(); i++) {
        string name;
        int builtin;
        agentObj[i].Get(XwebLabel::NAME, name);
        agentObj[i].Get(XwebLabel::BUILTIN, builtin);
        if (name == agentName && builtin == 0) {
            agentObj[i].Get(XwebLabel::PLUSIN, delName);
            continue;
        } else {
            agents[XwebLabel::AGENTS].Add(agentObj[i]);
        }
    }

    if (!agents.SaveFile(agentsFileName)) {
        Errorf("SaveFile error");
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

//删除plugins文件夹下的真正的协议文件
E_ERROR CmdbManager::RemovePluginFile(const string &pluginFilePath, const string &delName) {
    if (delName.size() == 0) {
        Errorf("delName is empty");
        return ERROR_REMOVE_PLUGINFILE_FAIL;
    }
    string path = pluginFilePath + "/" + delName;
    if (CanAccess(path)) {
        writeSystemCmdWithoutResult("rm " + path);
    } else {
        Errorf("CanAccess error,path:%s", path.c_str());
        return ERROR_READ_FAIL;
    }
    return ERROR_NONE;
}

//处理config_ui.json文件
E_ERROR CmdbManager::DealConfigUiJson(const string &tmpConfigUiFileName, const string &dstConfigUiFileName, const string &dealName) {
    if (tmpConfigUiFileName.size() == 0 || dealName.size() == 0) {
        Errorf("tmpConfigUiFileName or dealName empty");
        return ERROR_PARAM_ERROR;
    }
    string tmpID = "";
    string tmpTitle = "";
    string dstID = "";
    string dstTitle = "";
    string tmpSrcDlgLayerID;
    string tmpDstDlgLayerID;

    if (dealName == "merge") {
        //合并
        CJsonObject srcConfObj;
        CJsonObject dstConfObj;
        srcConfObj.BindFile(tmpConfigUiFileName);
        dstConfObj.BindFile(dstConfigUiFileName);
        for (int i = 0; i < srcConfObj[XwebLabel::GROUPS].GetArraySize(); i++) {
            int index = -1;
            srcConfObj[XwebLabel::GROUPS][i].Get(XwebLabel::ID, tmpID);
            srcConfObj[XwebLabel::GROUPS][i].Get(XwebLabel::TITLE, tmpTitle);
            //dstConfigUiFileName
            for (int j = 0; j < dstConfObj[XwebLabel::GROUPS].GetArraySize(); j++) {
                dstConfObj[XwebLabel::GROUPS][j].Get(XwebLabel::ID, dstID);
                if (tmpID == dstID) {
                    //groups 层的对象
                    index = j;//如果有id相同的 则替换 否则 追加
                    CJsonObject tempSrcDlgObj;
                    tempSrcDlgObj = srcConfObj[XwebLabel::GROUPS][i];
                    CJsonObject tempDstDlgObj;
                    tempDstDlgObj = dstConfObj[XwebLabel::GROUPS][j];
                    //
                    for (int k = 0; k < tempSrcDlgObj[XwebLabel::DIALOGS].GetArraySize(); k++) {
                        //dialogs层对象
                        int flag = -1;
                        tempSrcDlgObj[XwebLabel::DIALOGS][k].Get(XwebLabel::ID, tmpSrcDlgLayerID);
                        for (int m = 0; m < tempDstDlgObj[XwebLabel::DIALOGS].GetArraySize(); m++) {
                            tempDstDlgObj[XwebLabel::DIALOGS][m].Get(XwebLabel::ID, tmpDstDlgLayerID);
                            if (tmpSrcDlgLayerID == tmpDstDlgLayerID) {
                                flag = m;//如果有dialogs里的数据元素有相同的 则替换
                                CJsonObject tmpObj;
                                tmpObj = tempSrcDlgObj[XwebLabel::DIALOGS][k];
                                tempDstDlgObj[XwebLabel::DIALOGS].Replace(flag, tmpObj);
                                break;
                            }
                        }
                        if (flag == -1) {
                            tempDstDlgObj[XwebLabel::DIALOGS].Add(tempSrcDlgObj[XwebLabel::DIALOGS][k]);
                        }
                    }
                    //处理完后 再更新
                    dstConfObj[XwebLabel::GROUPS].Replace(j, tempDstDlgObj);
                }
            }
            if (index == -1) {
                //如果没有相同id的 则追加
                dstConfObj[XwebLabel::GROUPS].Add(srcConfObj[XwebLabel::GROUPS][i]);
            }
        }
        dstConfObj.SaveFile(dstConfigUiFileName);

    } else if (dealName == "cover") {
        //覆盖
        writeSystemCmdWithoutResult("cp  " + tmpConfigUiFileName + " " + dstConfigUiFileName);
    } else {
        Errorf("dealName:%s, illegal", dealName.c_str());
        return ERROR_PARAM_ERROR;
    }

    return ERROR_NONE;
}



