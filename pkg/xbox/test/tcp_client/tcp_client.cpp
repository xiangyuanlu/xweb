#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <iostream>
#include "common/tcp_client.h"
#include "common/time.h"

using namespace std;

int main(int argc, char **argv) {
    map<int, shared_ptr<XTcpClient>> clients;
    for (int i = 0; i < 10; i++) {
        shared_ptr <XTcpClient> client = make_shared<XTcpClient>();
        cout << i << " try connect " << endl;
        client->Connect("192.168.4.141", 8001);
        clients[i] = client;
    }
    Time::msleep(3000);
    int k = 0;
/*    while (k++ < 3) {
        for (int i = 0; i < 9; i++) {
            string recv_msg;
            cout<<i<<" try to recv"<<endl;
            int ret = clients[i]->Recv(recv_msg);
            cout << i << " recv_msg size:" << ret << ", "<< recv_msg << endl;
        }
        Time::msleep(1000);
    }*/
        for (int i = 0; i < 10; i++) {
            cout<<"close "<<i<<endl;
          clients[i]->Close();
      }
    while(true);
    return 1;
}
