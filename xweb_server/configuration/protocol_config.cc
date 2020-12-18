#include <algorithm>
#include <iostream>
#include <time.h>

#include "common/config.h"
#include "common/shell_util.h"
#include "http/multipart_parser.h"
#include "server_config.h"
#include "template/loadManage.h"
#include "cmdb/cmdb_manager.h"

using namespace xbrother;

void protocolListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    S_Page page;
    string number = con.getRequest().getArg(XwebLabel::NUMBER);
    if (number.size() == 0) {
        page.number = 1;
    } else {
        page.number = decStringToInt(number);
    }
    string size = con.getRequest().getArg(XwebLabel::SIZE);
    if (size.size() == 0) {
        page.size = 10000;
    } else {
        page.size = decStringToInt(size);
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::PROTOCOLS);
    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);

    CJsonObject obj;
    if (!obj.BindFile(globalCfg["file_protocols"])) {
        Errorf("protocolListHandler BindFile error");
        respObj.SetFail(ERROR_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    int lenArr = obj["protocols"].GetArraySize();
    for (int i = 0; i < lenArr; i++) {
        CJsonObject tmpObj;
        obj["protocols"].Get(i, tmpObj);
        dataObj[XwebLabel::PROTOCOLS].Add(tmpObj);
    }
    page.total = lenArr;

    CJsonObject pageObj;
    pageObj.Set(XwebLabel::NUMBER, page.number);
    pageObj.Set(XwebLabel::SIZE, page.size);
    pageObj.Set(XwebLabel::TOTAL, page.total);

    dataObj.Set(XwebLabel::PAGE, pageObj);

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

E_ERROR moveToProtocolPath(std::vector<string> &files, const string &protoPath) {
    int file_cnt = files.size();
    for (int i = 0; i < file_cnt; i++) {
        auto src = replaceString(replaceString(replaceString(files[i], "(", "\\("), ")", "\\)"), " ", "\\ ");
        string dst = protoPath;
        string cmd = "mv " + src + " " + dst;
        auto r = system(cmd.c_str());
        if (r != 0) {
            Errorf("move fail, cmd:%s", cmd.c_str());
            return ERROR_MV_PROTOFILE_FAIL;
        }
    }
    return ERROR_NONE;
}

void protocolImportHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();

    CJsonObject respObj;
    if (req.method != "POST") { // 处理文件上传
        Errorf("pluginImportHandler fail method != POST");
        respObj.SetFail(ERROR_PARAM_ERROR);
        resp.body = Slice(respObj.ToString());
        return;
    }
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int) idx + strlen("boundary="));

    std::vector<string> files;

    //0--解析出协议描述文件
    MultiPartParser multiPartParser(boundary);
    multiPartParser.bind(req.getBody().toString());

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    for (int i = 0; i < multiPartParser.partCount(); i++) {
        PartParser *parser = multiPartParser.partParser(i);
        if (parser->fileName() == "") {
            continue;
        }
        string fpath = "/tmp/" + parser->fileName();
        file::writeContent(fpath, parser->content());

        //解压
        writeSystemCmdWithoutResult("mv " + fpath + " " + globalCfg["dir_protocol"]);

        string new_path = globalCfg["dir_protocol"] + "/" + parser->fileName();
        CJsonObject srcObj, proObj, newObj;
        srcObj.BindFile(new_path);
        if (CanAccess(globalCfg["file_protocols"])) {
            proObj.BindFile(globalCfg["file_protocols"]);
        } else {
            proObj.AddEmptySubArray(XwebLabel::PROTOCOLS);
        }
        string name, desc, agent, version;
        srcObj.Get(XwebLabel::PROTOCOL, name);
        srcObj.Get(XwebLabel::DESCRIPTION, desc);
        srcObj.Get(XwebLabel::VERSION, version);
        srcObj.Get(XwebLabel::AGENT, agent);
        if (name == "" || desc == "" || version == "" || agent == "") {
            Errorf("json file format error");
            respObj.SetFail(ERROR_FILE_CHECK_FAILED);
            resp.body = Slice(respObj.ToString());
            return;
        }
        newObj.Set(XwebLabel::NAME, name);
        newObj.Set(XwebLabel::DESC, desc);
        newObj.Set(XwebLabel::VERSION, version);
        newObj.Set(XwebLabel::AGENT, agent);
        newObj.Set(XwebLabel::UPDATE_AT, GetSystemTimeCount());

        if (name == "lecs" || name == "modbusASCII" || name == "modbusRTU" || name == "modbusTCP" || name == "rainbowC02" || name == "santak") {
            newObj.Set(XwebLabel::BUILTIN, 1);
        } else {
            newObj.Set(XwebLabel::BUILTIN, 0);
        }

        int index = -1;
        for (int i = 0; i < proObj[XwebLabel::PROTOCOLS].GetArraySize(); i++) {
            string pro_name;
            proObj[XwebLabel::PROTOCOLS][i].Get(XwebLabel::NAME, pro_name);
            if (pro_name.compare(name) == 0) {
                index = i;
                break;
            }
        }
        if (index != -1) {
            proObj[XwebLabel::PROTOCOLS].Replace(index, newObj);
        } else {
            proObj[XwebLabel::PROTOCOLS].Add(newObj);
        }

        proObj.SaveFile(globalCfg["file_protocols"]);
        OpLog::Instance()->writeOpLog("admin", "工程配置->协议描述文件管理", "新增", getClientIp(con), "add " + parser->fileName(), "成功");
        files.push_back(fpath);
    }

    system("killall xboard");
    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

void protocolDeleteHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;
    string protoName = req.args[XwebLabel::NAME];
    if (protoName.size() == 0) {
        Errorf("protocolDeleteHandler param error");
        respObj.SetFail(ERROR_PARAM_ERROR);
        resp.body = Slice(respObj.ToString());
        return;
    }
    string oplog = "delete";

    // 先删除protocols.json索引文件 的选定的数组元素 要判断下builtin 是否内置，0:否,1:是  内置协议不可删除
    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    CmdbManager *cmdb = CmdbManager::Instance();
    if (cmdb->DelProtocolsJsonFile(globalCfg["file_protocols"], protoName) != ERROR_NONE) {
        Errorf("protocolDeleteHandler Delete fail");
        respObj.SetFail(ERROR_DELETE_PROTOFILE_FAIL);
        resp.body = Slice(respObj.ToString());
        return;
    }

    // 再删除protocol文件夹下的真正的协议文件
    if (cmdb->RemoveProtoFile(globalCfg["dir_protocol"], protoName) != ERROR_NONE) {
        Errorf("protocolDeleteHandler Remove ProtoFile fail");
        respObj.SetFail(ERROR_REMOVE_PROTOFILE_FAIL);
        resp.body = Slice(respObj.ToString());
        OpLog::Instance()->writeOpLog("admin", "工程配置->协议描述文件管理", "删除", getClientIp(con), oplog, "失败");
        return;
    }
    oplog = oplog + " " + protoName + ".json";
    OpLog::Instance()->writeOpLog("admin", "工程配置->协议描述文件管理", "删除", getClientIp(con), oplog, "成功");

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

//获取采集组件列表
void pluginListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    S_Page page;
    string number = con.getRequest().getArg(XwebLabel::NUMBER);
    if (number.size() == 0) {
        page.number = 1;
    } else {
        page.number = decStringToInt(number);
    }
    string size = con.getRequest().getArg(XwebLabel::SIZE);
    if (size.size() == 0) {
        page.size = 10000;
    } else {
        page.size = decStringToInt(size);
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(XwebLabel::AGENTS);
    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);

    CJsonObject obj;
    if (!obj.BindFile(globalCfg["file_agents"])) {
        Errorf("pluginListHandler BindFile error");
        respObj.SetFail(ERROR_READ_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    int lenArr = obj["agents"].GetArraySize();
    for (int i = 0; i < lenArr; i++) {
        CJsonObject tmpObj;
        obj["agents"].Get(i, tmpObj);
        dataObj[XwebLabel::AGENTS].Add(tmpObj);
    }
    page.total = lenArr;

    CJsonObject pageObj;
    pageObj.Set(XwebLabel::NUMBER, page.number);
    pageObj.Set(XwebLabel::SIZE, page.size);
    pageObj.Set(XwebLabel::TOTAL, page.total);

    dataObj.Set(XwebLabel::PAGE, pageObj);

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//导入采集组件
void pluginImportHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();

    string oplog = "";
    CJsonObject respObj;
    if (req.method != "POST") { // 处理文件上传
        Errorf("pluginImportHandler fail method != POST");
        respObj.SetFail(ERROR_PARAM_ERROR);
        resp.body = Slice(respObj.ToString());
        return;
    }
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int) idx + strlen("boundary="));

    std::vector<string> files;

    //0--解析出协议描述文件
    MultiPartParser multiPartParser(boundary);
    multiPartParser.bind(req.getBody().toString());

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    for (int i = 0; i < multiPartParser.partCount(); i++) {
        PartParser *parser = multiPartParser.partParser(i);
        if (parser->fileName() == "") {
            continue;
        }
        //string fpath = globalCfg.at("dir_protocol_upload") + "/" + parser->fileName();
        string fpath = "/tmp/" + parser->fileName();
        file::writeContent(fpath, parser->content());
        oplog = "add " + parser->fileName();
        //解压
        Errorf("fpath:%s", fpath.c_str());
        writeSystemCmdWithoutResult("tar xzf " + fpath + " -C /tmp/");
        writeSystemCmdWithoutResult("cp /tmp/plugins/*.so " + globalCfg["dir_plugins"]);
        CJsonObject descObj;
        if (!descObj.BindFile("/tmp/desc.json")) {
            Errorf("jsonfile desc.json miss");
            respObj.SetFail(ERROR_FILE_CHECK_FAILED);
            resp.body = Slice(respObj.ToString());
            return;
        }
        if (descObj[XwebLabel::AGENTS].GetArraySize() <= 0) {
            Errorf("desc.json file format error");
            respObj.SetFail(ERROR_FILE_CHECK_FAILED);
            resp.body = Slice(respObj.ToString());
            return;
        }

        //根据 dealConfig 开始处理config_ui.json文件
        string dealConfig = "";
        descObj.Get(XwebLabel::CONFIG_UI, dealConfig);
        if (dealConfig.size() != 0) {
            Errorf("DealConfigUiJson start");
            CmdbManager *cmdb = CmdbManager::Instance();
            if (cmdb->DealConfigUiJson("/tmp/config_ui.json", globalCfg["file_config_ui"], dealConfig) != ERROR_NONE) {
                Errorf("DealConfigUiJson fail");
            }
            Errorf("DealConfigUiJson end");
        }
        //删除desc.json里的config_ui键值
        descObj.Delete(XwebLabel::CONFIG_UI);
        descObj.SaveFile("/tmp/desc.json");
        descObj.BindFile("/tmp/desc.json");
        string strPlugins = "|plugins:";
        for (int i = 0; i < descObj[XwebLabel::AGENTS].GetArraySize(); i++) {
            string src_md5, name, dest_md5, srcName, version, desc;
            //descObj[XwebLabel::AGENTS][i].Get(XwebLabel::MD5, src_md5);
            descObj[XwebLabel::AGENTS][i].Get(XwebLabel::PLUSIN, name);
            strPlugins = strPlugins + name;
            if (i != descObj[XwebLabel::AGENTS].GetArraySize() - 1) {
                strPlugins = strPlugins + ",";
            }
            descObj[XwebLabel::AGENTS][i].Get(XwebLabel::NAME, srcName);
            descObj[XwebLabel::AGENTS][i].Get(XwebLabel::VERSION, version);
            descObj[XwebLabel::AGENTS][i].Get(XwebLabel::DESC, desc);
            if (/*src_md5 == "" || */name == "" || srcName == "" || version == "" || desc == "") {
                Errorf("desc.json file format error, name:%s, srcName:%s, version:%s, desc:%s", name.c_str(), srcName.c_str(), version.c_str(), desc.c_str());
                respObj.SetFail(ERROR_FILE_CHECK_FAILED);
                resp.body = Slice(respObj.ToString());
                return;
            }
            /*
            writeSystemCmdWithResultNoEndl("md5sum " + globalCfg["dir_plugins"] + "/" + name, dest_md5);
            std::vector<string> vctMd5 = splitString(dest_md5, " ");
            if (src_md5.compare(vctMd5[0]) != 0) {
                Errorf("md5 fail: src:%s, dest:%s", src_md5.c_str(), vctMd5[0].c_str());
                respObj.SetFail(ERROR_FILE_CHECK_FAILED);
                resp.body = Slice(respObj.ToString());
                return;
            }*/
        }

        if (!CanAccess(globalCfg["file_agents"])) {
            writeSystemCmdWithoutResult("cp /tmp/desc.json " + globalCfg["file_agents"]);
        } else {
            CJsonObject agentObj;
            agentObj.BindFile(globalCfg["file_agents"]);
            for (int i = 0; i < descObj[XwebLabel::AGENTS].GetArraySize(); i++) {
                int index = -1;
                string desc_so_name;
                descObj[XwebLabel::AGENTS][i].Get(XwebLabel::NAME, desc_so_name);
                for (int j = 0; j < agentObj[XwebLabel::AGENTS].GetArraySize(); j++) {
                    string so_name;
                    agentObj[XwebLabel::AGENTS][j].Get(XwebLabel::NAME, so_name);
                    if (so_name.compare(desc_so_name) == 0) {
                        index = j;
                        CJsonObject tempObj;
                        tempObj = descObj[XwebLabel::AGENTS][i];
                        tempObj.Set(XwebLabel::UPDATE_AT, GetSystemTimeCount());
                        agentObj[XwebLabel::AGENTS].Replace(index, tempObj);
                        break;
                    }
                }
                if (index == -1) {
                    agentObj[XwebLabel::AGENTS].Add(descObj[XwebLabel::AGENTS][i]);
                }
            }
            agentObj.SaveFile(globalCfg["file_agents"]);
            oplog = oplog + strPlugins + "|config_ui:" + dealConfig;
            OpLog::Instance()->writeOpLog("admin", "工程配置->采集组件管理", "新增", getClientIp(con), oplog, "成功");
        }
        files.push_back(fpath);
        //删除临时文件
        writeSystemCmdWithoutResult("rm -rf /tmp/desc.json");
        writeSystemCmdWithoutResult("rm -rf /tmp/plugins/");
        writeSystemCmdWithoutResult("rm -rf " + fpath);
        writeSystemCmdWithoutResult("rm -rf /tmp/config_ui.json");
    }

    system("killall xboard");
    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

//删除拓展代理
void pluginDeleteHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;
    string pluginName = req.args[XwebLabel::NAME];
    if (pluginName.size() == 0) {
        Errorf("pluginDeleteHandler param error");
        respObj.SetFail(ERROR_PARAM_ERROR);
        resp.body = Slice(respObj.ToString());
        return;
    }
    string oplog = "delete";

    // 先删除agents.json索引文件 的选定的数组元素 要判断下builtin 是否内置，0:否,1:是  内置协议不可删除
    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    CmdbManager *cmdb = CmdbManager::Instance();
    string delName;
    if (cmdb->DelAgentsJsonFile(globalCfg["file_agents"], pluginName, delName) != ERROR_NONE) {
        Errorf("pluginDeleteHandler Delete fail");
        respObj.SetFail(ERROR_DELETE_PLUGINFILE_FAIL);
        resp.body = Slice(respObj.ToString());
        return;
    }

    // 再删除plugins文件夹下的真正的协议文件
    if (cmdb->RemovePluginFile(globalCfg["dir_plugins"], delName) != ERROR_NONE) {
        Errorf("pluginDeleteHandler Remove ProtoFile fail");
        respObj.SetFail(ERROR_REMOVE_PLUGINFILE_FAIL);
        resp.body = Slice(respObj.ToString());
        OpLog::Instance()->writeOpLog("admin", "工程配置->协议描述文件管理", "删除", getClientIp(con), oplog, "失败");
        return;
    }
    oplog = oplog + " " + delName;
    OpLog::Instance()->writeOpLog("admin", "工程配置->协议描述文件管理", "删除", getClientIp(con), oplog, "成功");

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

