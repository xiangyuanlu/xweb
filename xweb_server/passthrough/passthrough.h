#pragma once

#include <map>
#include <memory>
#include <string>
#include <mutex>
#include "common/log.h"
#include "common/CJsonObject.h"
#include "common/serial_to_net.h"

using namespace std;
struct ThroughConfig {
    string com;
    int port;//tcp 监听端口
    int count; //tcp 监听最大个数
    int baudrate;
    int stopbits;
    int databits;
    string parity;
    string flow_control;
    int timeout;
    int enabled; //1-enable 0-disable
};

/*PassThrough
 * 功能：接收配置更改、状态更改、
 * 配置文件：
 */
class PassThrough {
public:
    static PassThrough *Inst() {
        if (m_inst == nullptr) {
            m_mutex.lock();
            if (m_inst == nullptr) {
                m_inst = new PassThrough();
            }
            m_mutex.unlock();
        }
        return m_inst;
    }

    void SetConfigPath(const string &path);

    void Init();

    //更改透传配置
    bool UpdateConfig(const ThroughConfig &config);

    //从全集16个串口中选取硬件平台对应的个数，如A02只需要6个，C02需要10个
    string GetConfigString();

private:
    static PassThrough *m_inst;
    static mutex m_mutex;
    PassThrough() {}
    ~PassThrough(){}


    bool parseConfigFile();

    //更改透传状态
    bool updateStatus(const string &name);

private:
    string m_path;
    string m_sConfig;
    map<string, shared_ptr<ThroughConfig>> m_configs;
    map<string, shared_ptr<SerialToNet>> m_servers;
};
