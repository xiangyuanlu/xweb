#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <iostream>
#include <mutex>
#include "common/tcp_server.h"
#include "common/time.h"
using namespace std;

class Test {
public:
    static Test *Inst() {
        if (m_inst == nullptr) {
            m_mutex.lock();
            if (m_inst == nullptr) {
                m_inst = new Test();
            }
            m_mutex.unlock();
        }
        return m_inst;
    }
    void update(int fd, int port, const string &msg) {
        cout<<"recv socket msg: "<<msg<<endl;
        //m_server->SetResponse("it's me, Test");
    }
    void bind() {
        TcpRecvProcess recv_process = std::bind(&Test::update, this, _1, _2);
        m_server = make_shared<XTcpServer>();
        m_server->SetParam(8001, 10);
        m_server->SetResponse("ok");
        m_server->SetCallback(recv_process);
        m_server->Start();
        auto broadHandler = [&]() {
            while (true) {
                if (m_server->IsListen()) {
                    string msg = "hello world";
                    m_server->BroadcastMsg(msg);
                    Time::msleep(1000);
                }
            }
        };
        std::thread broadThread(broadHandler);
        broadThread.detach();
    }
private:
    static Test *m_inst;
    static mutex m_mutex;
    Test() {
    };
    shared_ptr<XTcpServer> m_server;
};
Test* Test::m_inst = nullptr;
mutex Test::m_mutex;

int main(int argc, char **argv) {
    Test *p = Test::Inst();
    p->bind();

    while(true);

    return 1;
}
