#include "passthrough/passthrough.h"
#include "common/system.h"
#include "common/string.h"
#include "common/tty.h"
#include "common/transfer.h"

PassThrough* PassThrough::m_inst = nullptr;
mutex PassThrough::m_mutex;
/*typedef enum {
        flowcontrol_none = 0,
        flowcontrol_software,
        flowcontrol_hardware
    } flowcontrol_t;

    typedef enum {
        parity_none = 0,
        parity_odd = 1,
        parity_even = 2,
        parity_mark = 3,
        parity_space = 4
    } parity_t;
    */

map<string, int> map_flowcontrol;
map<string, int> map_parity;


//设置配置文件，并解析配置文件
void PassThrough::SetConfigPath(const string &path) {
    m_path = path;
    parseConfigFile();
}

//解析配置文件的内容，到内存中
bool PassThrough::parseConfigFile() {
    Errorf("%s path %s", __FUNCTION__, m_path.c_str());
    if (m_path.size() == 0) {
        Errorf("%s fail path none", __FUNCTION__);
        return false;
    }
    CJsonObject root_obj;
    root_obj.ParseFile(m_path);
    CJsonObject com_array = root_obj["data"];
    if (com_array.GetArraySize() == 0) {
        Errorf("%s has no com", m_path.c_str());
        return false;
    }
    //清空已有配置，生成新的配置
    m_configs.clear();
    int array_size = com_array.GetArraySize();
    int ttys_count = Tty::GetTtysCount();
    int min_count = (ttys_count < array_size) ? ttys_count : array_size;
    if (min_count == 0) {
        Errorf("%s fail min_count == 0");
        return false;
    }

    for (int i = 0; i < min_count; i++) {
        CJsonObject obj = com_array[i];
        shared_ptr<ThroughConfig> p = make_shared<ThroughConfig>();
        bool ret = obj.Get("com", p->com);
        if (!ret) Errorf("com error");
        ret &= obj.Get("port", p->port);
        if (!ret) Errorf("port error");
        ret &= obj.Get("count", p->count);
        if (!ret) Errorf("count error");
        ret &= obj.Get("baudrate", p->baudrate);
        if (!ret) Errorf("baudrate error");
        ret &= obj.Get("stopbits", p->stopbits);
        if (!ret) Errorf("stopbits error");
        ret &= obj.Get("databits", p->databits);
        if (!ret) Errorf("databits error");
        ret &= obj.Get("parity", p->parity);
        if (!ret) Errorf("parity error");
        ret &= obj.Get("flow_control", p->flow_control);
        if (!ret) Errorf("flow_control error");
        ret &= obj.Get("timeout", p->timeout);
        if (!ret) Errorf("timeout error");
        ret &= obj.Get("enabled", p->enabled);
        if (!ret) {
            Errorf("%s is illegal", m_path.c_str());
            m_configs.clear();
            return false;
        }
        m_configs[p->com] = p;
    }
    return true;
}

bool PassThrough::UpdateConfig(const ThroughConfig &config) {
    Infof("PassThrough %s", __FUNCTION__);
    if (m_path.size() == 0) {
        Errorf("%s fail path none", __FUNCTION__);
        return false;
    }

    //打开配置文件
    CJsonObject root_obj;
    if (!root_obj.ParseFile(m_path)) {
        Errorf("parse file fail:%s", m_path);
        return false;
    }
    int com_count = root_obj["data"].GetArraySize();
    int index;
    for (index = 0; index < com_count; index++) {//ttyS从1开始增
        CJsonObject &obj = root_obj["data"][index];
        if (obj("com") == config.com) {
            break;
        }
    }
    if (index > com_count) {
        Errorf("%s fail: not found ttyS%d in %s, com_count:%d", __FUNCTION__, index, m_path.c_str(), com_count);
        return false;
    }

    //更新配置信息
    root_obj["data"][index].Set("port", config.port);
    root_obj["data"][index].Set("count", config.count);
    root_obj["data"][index].Set("baudrate", config.baudrate);
    root_obj["data"][index].Set("databits", config.databits);
    root_obj["data"][index].Set("stopbits", config.stopbits);
    root_obj["data"][index].Set("parity", config.parity);
    root_obj["data"][index].Set("flow_control", config.flow_control);
    root_obj["data"][index].Set("enabled", config.enabled);

    //保存配置
    if (!root_obj.SaveFile(m_path)) {
        Errorf("%s save config fail", __FUNCTION__);
        return false;
    }

    //重新解析配置到内存
    if (!parseConfigFile()) {
        Errorf("%s parseConfigFile fail", __FUNCTION__);
        return false;
    }

    //根据端口的新配置，更改监听状态
    if (!updateStatus(config.com)) {
        Errorf("%s updateStatus fail", __FUNCTION__);
        return false;
    }
    return true;
}

string PassThrough::GetConfigString() {
    int ttys_count = Tty::GetTtysCount();
    Errorf("%s ttys_count:%d", __FUNCTION__, ttys_count);
    CJsonObject dest_obj;
    dest_obj.AddEmptySubArray("data");

    if (!parseConfigFile()) {
        Errorf("%s parseConfigFile fail", __FUNCTION__);
        return dest_obj.ToString();
    }
    int array_size = m_configs.size();
    int min_count = (ttys_count < array_size) ? ttys_count : array_size;
    if (min_count == 0) {
        Errorf("%s fail min_count == 0");
        return dest_obj.ToString();
    }
    for (int index = 1; index <= min_count; index++) {
        string key = "ttyS" + to_string(index);
        if (m_configs.find(key) != m_configs.end()) {
            CJsonObject obj;
            obj.Set("com", m_configs[key]->com);
            obj.Set("port", m_configs[key]->port);
            obj.Set("count", m_configs[key]->count);
            obj.Set("baudrate", m_configs[key]->baudrate);
            obj.Set("databits", m_configs[key]->databits);
            obj.Set("stopbits", m_configs[key]->stopbits);
            obj.Set("parity", m_configs[key]->parity);
            obj.Set("flow_control", m_configs[key]->flow_control);
            obj.Set("enabled", m_configs[key]->enabled);

            dest_obj["data"].Add(obj);
            Errorf("add key:%s", key.c_str());
        }
    }
    dest_obj.Set("error_code", "00");
    dest_obj.Set("error_msg", "Succeed");
    return dest_obj.ToString();
}

//初始化：实例化各个透传端口，根据enabled，开启/停止服务
void PassThrough::Init() {
    for (auto iter = m_configs.begin(); iter != m_configs.end(); iter++) {
        auto &com = iter->first;
        auto &c = iter->second;
        if (m_servers.find(com) == m_servers.end()) {
            shared_ptr<SerialToNet> p = make_shared<SerialToNet>();
            p->SetTcpServerParam(c->port, c->count);
            //把字符串转化为com模块需要的数字
            int parity = (map_parity.find(c->parity) != map_parity.end() ? map_parity[c->parity] : 0);
            int flow_control = (map_flowcontrol.find(c->flow_control) != map_flowcontrol.end() ? map_flowcontrol[c->flow_control] : 0);
            string com_name = "/dev/" + c->com;
            p->SetComParam(com_name, c->baudrate, parity,  c->databits, c->stopbits, flow_control, c->timeout);
            m_servers[com] = p;
            Infof("%s create %s SerialToNet", __FUNCTION__, com.c_str());
        }
        if (c->enabled > 0) {
            m_servers[com]->Start();
        } else {
            m_servers[com]->Stop();
        }
    }
    map_flowcontrol["None"] = 0;
    map_flowcontrol["XON/XOFF"] = 1;
    map_flowcontrol["DTR/DSR"] = 2;
    map_flowcontrol["RTS/CTS"] = 2;
    map_parity["None"] = 0;
    map_parity["Odd"] = 1;
    map_parity["Even"] = 2;
    map_parity["Mark"] = 3;
    map_parity["Space"] = 4;

    return;
}

bool PassThrough::updateStatus(const string &com) {
    if (m_configs.find(com) == m_configs.end()) {
        return false;
    }
    if (m_configs[com]->enabled > 0) {
        m_servers[com]->Start();
    } else {
        m_servers[com]->Stop();
    }
    return true;
}
