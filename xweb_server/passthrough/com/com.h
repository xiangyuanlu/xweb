#pragma once
#include <memory>
#include <string>
#include <unordered_map>

#include "passthrough/com/WzSerialPort.h"
using namespace std;

/*
 * typedef enum {
        flowcontrol_none = 0,
        flowcontrol_software,
        flowcontrol_hardware
    } flowcontrol_t;

    typedef enum {
        parity_none = 0,
        parity_odd = 1,
        parity_even = 2,
        parity_mark = 3,
        parity_space = 4
    } parity_t;

    */

class WzSerialPort;
class Com {
 public:
  Com(const string &com, int baudrate, int parity, const string &addr,
      int databit, int stopbit, int flow_control, int timeout = 1000);
  ~Com() {}

  int Connect();
  int Close();
  int Flush();  //刷新socket/comm读缓存区
  int Send(const char *buf, size_t len);
  int Recv(char *buf, size_t len);
  int RawRecv(char *buf, size_t len);
  int RawSend(char *buf, size_t len);
  bool IsConnected();
  void Reset(const string &com, int baudrate, int parity, const string &addr,
             int databit, int stopbit, int flow_control, int timeout = 1000);
  int OpenOnly();

 private:
  WzSerialPort port_;
  string com_;
};

class ComInfo {
 private:
  /* data */
 public:
  ComInfo() {}
  ~ComInfo() {}

  int GetPortInfo(const std::string &comName, int &baud, int &stopBit,
                  int &dataBit, std::string &parity, std::string &flowCtl);
};
