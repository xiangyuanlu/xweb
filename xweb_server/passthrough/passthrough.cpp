#include "passthrough/passthrough.h"
#include "common/system.h"
#include "common/tty.h"
#include "common/transfer.h"

PassThrough* PassThrough::m_inst = nullptr;
mutex PassThrough::m_mutex;

//设置配置文件，并解析配置文件
void PassThrough::SetConfigPath(const string &path) {
    m_path = path;
    parseConfigFile();
}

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

    if (m_configs.size() > 0) {
        m_configs.clear();
    }

    for (int i = 0; i < com_array.GetArraySize(); i++) {
        CJsonObject obj = com_array[i];
        shared_ptr<ThroughConfig> p = make_shared<ThroughConfig>();
        bool ret = obj.Get("com", p->com);
        ret &= obj.Get("port", p->port);
        ret &= obj.Get("count", p->count);
        ret &= obj.Get("baudrate", p->baudrate);
        ret &= obj.Get("stopbits", p->stopbits);
        ret &= obj.Get("databits", p->databits);
        ret &= obj.Get("parity", p->parity);
        ret &= obj.Get("flow_control", p->flow_control);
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
    Errorf("%s", __FUNCTION__);
    if (m_path.size() == 0) {
        Errorf("%s fail path none", __FUNCTION__);
        return false;
    }

    //打开配置文件
    CJsonObject root_obj;
    root_obj.ParseFile(m_path);
    int com_count = root_obj["data"].GetArraySize();
    int index;
    for (int index = 1; index <= com_count; index++) {
        string com = "/dev/ttyS" + to_string(index);
        CJsonObject &obj = root_obj["data"][index];
        if (obj("com") == config.com) {
            break;
        }
    }
    if (index > com_count) {
        Errorf("%s fail: not found /dev/ttyS%d in %s, com_count:%d", __FUNCTION__, index, m_path.c_str(), com_count);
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
    root_obj.SaveFile(m_path);
    //重新解析配置到内存
    parseConfigFile();
    //根据端口的新配置，更改监听状态
    changeServerStatus(config.com);
    return true;
}

string PassThrough::GetConfigString() {
    int ttys_count = Tty::GetTtysCount();
    Errorf("%s ttys_count:%d", __FUNCTION__, ttys_count);
    CJsonObject dest_obj;
    dest_obj.Set("error_code", "00");
    dest_obj.Set("error_msg", "Succeed");
    dest_obj.AddEmptySubArray("data");

    if (!parseConfigFile()) {
        Errorf("%s parseConfigFile fail", __FUNCTION__);
        return "";
    }
    int array_size = m_configs.size();
    int min_count = (ttys_count < array_size) ? ttys_count : array_size;

    for (int index = 0; index < min_count; index++) {
        string key = "/dev/ttyS" + to_string(index + 1);
        if (m_configs.find(key) != m_configs.end()) {
            CJsonObject obj;
            auto p = m_configs["/dev/ttyS" + to_string(index + 1)];
            obj.Set("com", p->com);
            obj.Set("port", p->port);
            obj.Set("count", p->count);
            obj.Set("baudrate", p->baudrate);
            obj.Set("databits", p->databits);
            obj.Set("stopbits", p->stopbits);
            obj.Set("parity", p->parity);
            obj.Set("flow_control", p->flow_control);
            obj.Set("enabled", p->enabled);

            dest_obj["data"].Add(obj);
        }
    }
    return dest_obj.ToString();
}

void PassThrough::initServer() {
    for (auto iter = m_configs.begin(); iter != m_configs.end(); iter++) {
        if (iter->second->enabled) {
            auto &com = iter->first;
            if (m_tcpServers.find(com) == m_tcpServers.end()) {
                shared_ptr<TcpServer> p = make_shared<TcpServer>();
                p->SetParam(iter->second->port, iter->second->count);
                TcpRecvProcess recv_process = std::bind(&PassThrough::msgProcess, this, _1, _2);
                p->SetCallback(recv_process);
                p->StartListen();
                m_tcpServers[com] = p;
                Infof("%s not have %s, new it and start listen", __FUNCTION__, com.c_str());
            } else {
                Infof("%s has %s, start listen", __FUNCTION__, com.c_str());
                m_tcpServers[com]->StartListen();
            }
        }
    }
    return;
}

void PassThrough::changeServerStatus(const string &com) {
    if (m_tcpServers.find(com) == m_tcpServers.end()) {
        shared_ptr<TcpServer> p = make_shared<TcpServer>();
        p->SetParam(m_configs[com]->port, m_configs[com]->count);
        TcpRecvProcess recv_process = std::bind(&PassThrough::msgProcess, this, _1, _2);
        p->SetCallback(recv_process);
        m_tcpServers[com] = p;
        return;
    }
    if (m_configs[com]->enabled == true) {
        m_tcpServers[com]->StartListen();
    } else {
        m_tcpServers[com]->StopListen();
    }
}

void PassThrough::msgProcess(int port, const string &msg) {

}