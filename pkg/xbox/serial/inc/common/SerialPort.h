#pragma once
#include <string>

using namespace std;

class SerialPort {
 public:
  SerialPort(const string &name);

  int Open();
  int Close();
  int SetBaudRate(int baudrate);
  int SetReadTimeout(int timeout);

  int Read(char *buffer, int length);

  int Write(const char *buffer, int length);

  private:
  string portName;
  int fdSp;
  int baudrate;
  int readTimeout;
};
