#include "common/com.h"

#include <string.h>

#include <map>

#include "WzSerialPort.h"
#include "common/log.h"
#include "common/string.h"

Com::Com(const string &commName, int baudrate, int parity, const string &addr,
         int databit, int stopbit, int flow_control, int timeout)
    : port_(timeout, commName, baudrate, parity, addr, databit, stopbit,
            flow_control) {
  Debugf(
      "comm transfer params info commName:%s,baudrate:%d,parity:%d,addr:%s,"
      "databit:%d, stopbit:%d, flow_control:%d,timeout:%d",
      commName.c_str(), baudrate, parity, addr.c_str(), databit, stopbit,
      flow_control, timeout);
  com_ = commName;
}

int Com::Connect() {
  int fd = port_.open();
  return fd;
}

int Com::Close() { port_.close(); }

int Com::Flush() { return port_.flushRreadBuffer(); }

int Com::Send(const char *buf, size_t len) { return port_.send(buf, len); }
int Com::RawSend(char *buf, size_t len) { return port_.RawWrite(buf, len); }
int Com::Recv(char *buf, size_t len) { return port_.receive(buf, len); }
int Com::RawRecv(char *buf, size_t len) { return port_.RawRead(buf, len); }

bool Com::IsConnected() {
  // cout<<"com "<<com_<<" is connected:"<<port_.isConnected()<<endl;
  return port_.isConnected();
}

void Com::Reset(const string &com, int baudrate, int parity, const string &addr,
                int databit, int stopbit, int flow_control, int timeout) {
  com_ = com;
  port_.reset(com, baudrate, parity, addr, databit, stopbit, flow_control,
              timeout);
  return;
}
