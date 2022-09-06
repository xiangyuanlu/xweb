#include "passthrough/com/com.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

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

int Com::OpenOnly() { return port_.openOnly(); }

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

int ComInfo::GetPortInfo(const std::string &comName, int &baud, int &stopBit,
                         int &dataBit, std::string &parity,
                         std::string &flowCtl) {
  int fd = ::open(comName.c_str(), O_RDWR);
  if (fd < 0) {
    return -1;
  }
  struct termios ts;
  memset(&ts, 0, sizeof(ts));

  if (tcgetattr(fd, &ts) != 0) {
    return -2;
  }

  uint dataBit_ = ts.c_cflag & CSIZE;
  switch (dataBit_) {
    case CS5:
      dataBit = 5;
      break;
    case CS6:
      dataBit = 6;
      break;
    case CS7:
      dataBit = 7;
      break;
    case CS8:
      dataBit = 8;
      break;
    default:
      dataBit = -1;
      break;
  }
  uint stopBit_ = ts.c_cflag & CSTOPB;
  if (stopBit_ > 0) {
    stopBit = 2;
  } else {
    stopBit = 1;
  }

  uint parity_ = ts.c_cflag & (CMSPAR | PARENB | PARODD);
  switch (parity_) {
    case (PARENB | PARODD):
      parity = "Odd";
      break;
    case (PARENB):
      parity = "Even";
      break;
    case 0:
      parity = "None";
      break;
    case (PARENB | CMSPAR | PARODD):
      parity = "Mark";
      break;
    case (PARENB | CMSPAR):
      parity = "Space";
      break;
    default:
      parity = "Unkown";
      break;
  }
  uint speed = cfgetospeed(&ts);
  switch (speed) {
    case B1200:
      baud = 1200;
      break;
    case B2400:
      baud = 2400;
      break;
    case B4800:
      baud = 4800;
      break;
    case B9600:
      baud = 9600;
      break;
    case B19200:
      baud = 19200;
      break;
    case B38400:
      baud = 38400;
      break;
    case B57600:
      baud = 57600;
      break;
    case B115200:
      baud = 115200;
      break;

    default:
      baud = 0;
      break;
  }
  uint xonxoff_ = ts.c_iflag & (IXON | IXOFF);
  uint rtscts_;
#ifdef CRTSCTS
  rtscts_ = ts.c_iflag & (CRTSCTS);
#elif defined CNEW_RTSCTS
  rtscts_ = ts.c_cflag & (CNEW_RTSCTS);
#else
#error "OS Support seems wrong."
#endif
  if (!(xonxoff_ & rtscts_)) {
    flowCtl = "None";
  } else if (xonxoff_) {
    flowCtl = "XON/XOFF";
  } else {
    flowCtl = "RTS/CTS";
  }

  ::close(fd);
  return 0;
}
