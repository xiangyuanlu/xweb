#pragma once

#include "utils.h"

struct ThroughConfig {
    string com;
    int server_port;
    int client_count;
    string baudrate;
    string stopbits;
    string databits;
    string parity;
    string flow_control;
    bool enabled;
};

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
    //更改透传状态
    void UpdateConfig(const ThroughConfig &config);



private:
    static PassThrough *m_inst;
    static mutex m_mutex;
    PassThrough() {}
    ~PassThrough(){};

private:
    string m_path;
    map<string, ThroughConfig> m_mapComToConfig;
};