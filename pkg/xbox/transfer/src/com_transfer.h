#pragma once
#include <string>
#include "common/transfer.h"
#include "WzSerialPort.h"
using namespace std;
class ComTransfer : public ITransfer {
public:
    ComTransfer(const string &commName,int baudrate,int parity,const string & addr,
            int databit,int stopbit,int flow_control, int timeout = 1000);
    int Connect();
    int Close();
    int Flush(); //刷新socket/comm读缓存区
    int Send(const char* buf, size_t len);
    int Recv(char* buf, size_t len);
    bool IsConnected();
    void Reset(const string &param);
private:
    WzSerialPort port_;
};
