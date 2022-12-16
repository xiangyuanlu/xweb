#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <iostream>
#include "glog/logging.h"
#include "common/json_config.h"
#include "common/log.h"
#include "common/string.h"
#include "common/transfer.h"
using namespace std;

bool send(string &outputStr) {
    string sAddr = "13";
    int flow_control = 0;
    string param = "transfer=ComTransfer;";
    param += "com=/dev/ttyS1;";
    param += "baudrate=9600;";
    param += "timeout=3000;";
    param += "addr=13;"; //该字段目前是出于无用处状态，可写为任意值
    param += "parity=None;";
    param += "databits=8;";
    param += "stopbits=1;";
    param += "flow_control=None";

    ITransfer *transfer = CreateTransfer(param.c_str());
    if (transfer == nullptr) {
        Errorf("open fail");
        return false;
    }
    if (transfer->Connect() < 0) {
        Errorf("Connect fail");
        transfer->Close();
        Destory(transfer);
        return false;
    }
    transfer->Flush();

    string msg = "01040000000271cb";
    int sendLength = 0;
    sendLength = msg.size() / 2;
    char *pMsgSend = new char[sendLength];
    String::StringToHexIntArray(msg, pMsgSend);

    auto length = transfer->Send((const char *) pMsgSend, sendLength);
    delete[] pMsgSend;

    std::vector<unsigned char> recvBuf;
    while (true) {
        std::vector<unsigned char> tmp_buf;
        tmp_buf.resize(50);
        int len = transfer->Recv((char *) &tmp_buf[0], 100);
        Errorf("len: %d", len);
        if (len <= 0) {
            break;
        }
        for(int i = 0; i < len; ++i) {
            recvBuf.push_back(tmp_buf[i]);
        }
    }
    Errorf("recvbufsize: %d", recvBuf.size());
    if (!recvBuf.empty()) {
        char *outBuf = new char[recvBuf.size() * 3 + 1];
        memset(outBuf, 0, recvBuf.size() * 3 + 1);
        for (int i = 0; i < recvBuf.size(); i++) {
            sprintf(outBuf + 2 * i, "%02x", recvBuf[i]);
        }
        outputStr = outBuf;
        outputStr = String::ToUpper(outputStr);
        transfer->Close();
        Destory(transfer);
        delete[] outBuf;
        return true;
    } else {
        Errorf("close");
        transfer->Close();
        Errorf("close finish");
        Destory(transfer);
        Errorf("Destory");
        return false;
    }
}

int main(int argc, char **argv) {
    string result;
    send(result);
    Errorf("result:%s", result.c_str());

    return 0;
}