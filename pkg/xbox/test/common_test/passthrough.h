#ifndef PASS_THROUGH
#define PASS_THROUGH
//#include "utils.h"
#include <map>
#include <memory>
#include <string>
#include <mutex>
#include "common/tcp.h"
#include "common/log.h"
#include "common/CJsonObject.h"
using namespace std;
struct ThroughConfig {
    string com;
    int port;//tcp 监听端口
    int count; //tcp 监听最大个数
    string baudrate;
    string stopbits;
    string databits;
    string parity;
    string flow_control;
    bool enabled;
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

    //更改透传配置
    bool UpdateConfig(const ThroughConfig &config);

    //更改透传状态
    void UpdateStatus(const string &name, bool status);

    //获取com的使用状态，xboard根据该接口决定是否开启采集
    bool GetComStatus(const string &com, bool &status);

    //从全集16个串口中选取硬件平台对应的个数，如A02只需要6个，C02需要10个
    string GetConfigString();

private:
    static PassThrough *m_inst;
    static mutex m_mutex;
    PassThrough() {}
    ~PassThrough(){}

    bool parseConfigFile();

    //把串口状态通知给采集
    //bool postComStatusToXboard(const string &com);

    //初始化各监听端口
    void initServer();

    //更新监听状态
    void changeServerStatus(const string &com);

    void msgProcess(int port, const string &msg);

private:
    string m_path;
    string m_sConfig;
    map<string, shared_ptr<ThroughConfig>> m_configs;
    map<string, shared_ptr<TcpServer>> m_tcpServers;
};
#endif