#include "passthrough.h"
#include "common/tcp.h"
#include "common/transfer.h"

PassThrough* PassThrough::m_inst = nullptr;
mutex PassThrough::m_mutex;

//设置配置文件，并解析配置文件
void PassThrough::SetConfigPath(const string &path) {
    m_path = path;
    CJsonObject root_obj;
    root_obj.ParseFile(m_path);
    CJsonObject com_array = root_obj["data"];
    if (com_array.GetArraySize() == 0) {
        Errorf("%s has no com", path.c_str());
        return false;
    }
    //如果太小
    if (m_configs.size() < com_array.GetArraySize()) {
        m_configs.reserve(com_array.GetArraySize());
    }
    if (m_configs.size() > 0) {
        m_configs.clear();
    }

    for (int i = 0; i < com_array.GetArraySize(); i++) {
        CJsonObject obj = com_array[i];
        shared_ptr<ThroughConfig> p = make_shared<ThroughConfig>();
        bool ret = obj.Get("com", p->com);
        ret &= obj.Get("server_port", p->server_port);
        ret &= obj.Get("client_count", p->client_count);
        ret &= obj.Get("baudrate", p->baudrate);
        ret &= obj.Get("stopbits", p->stopbits);
        ret &= obj.Get("databits", p->databits);
        ret &= obj.Get("parity", p->parity);
        ret &= obj.Get("flow_control", p->flow_control);
        ret &= obj.Get("enabled", p->enabled);
        if (!ret) {
            Errorf("%s is illegal", path.c_str());
            m_configs.clear();
            return false;
        }
        m_configs.push_back(p);
    }
    m_configs.shrink_to_fit();
}

void PassThrough::Init() {

}
