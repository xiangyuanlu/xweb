#pragma once

#include "utils.h"
#include "common/tcp.h"

struct ThroughConfig {
    string com;
    int server_port;
    int client_count;
    int baudrate;
    int stopbits;
    int databits;
    int parity;
    bool enabled;
    int flow_control;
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

private:
    static PassThrough *m_inst;
    static mutex m_mutex;
    PassThrough() {}
    ~PassThrough(){};

private:
    string m_path;
    vector<shared_ptr<ThroughConfig>> m_configs;
};