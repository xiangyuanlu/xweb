#include "common/shell.h"

#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <iostream>
#include <vector>

#include "common/log.h"
#include "common/string.h"

using namespace std;

void Shell::ExecCmdWithoutResult(const string &cmd) {
  putenv("LD_LIBRARY_PATH=/lib");
  system(cmd.c_str());
  putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
}

bool Shell::ExecCmdWithResultOriginal(const string &cmd, string &result) {
  FILE *stream = NULL;
  putenv("LD_LIBRARY_PATH=/lib");
  stream = popen(cmd.c_str(), "r");  //以只读方式打开
  if (stream == NULL) {              //判断是否打开失败
    putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
    return false;
  }

  char buffer[1024] = {0};
  while (fgets(buffer, sizeof(buffer), stream) != NULL) {  //循环读取
    result += buffer;
    memset(buffer, 0, sizeof(buffer));
  }

  pclose(stream);
  putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
  return true;
}

//输出结果去掉\n，适合于命令执行结果只有单行
bool Shell::ExecCmdWithResultNoEndl(const string &cmd, string &result) {
  putenv("LD_LIBRARY_PATH=/lib");
  FILE *stream = NULL;
  stream = popen(cmd.c_str(), "r");  //以只读方式打开
  if (stream == NULL) {              //判断是否打开失败
    putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
    return false;
  }

  char buffer[1024];
  memset(buffer, 0, sizeof(buffer));
  while (fgets(buffer, sizeof(buffer), stream) != NULL) {  //循环读取
    if (buffer[strlen(buffer) - 1] == '\n') {
      buffer[strlen(buffer) - 1] = '\0';
    }
    result += buffer;
    memset(buffer, 0, sizeof(buffer));
  }

  pclose(stream);
  putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
  return true;
}

void Shell::KillProcessWithPatten(const string &patten) {
  string cmd = "ps -ef | grep " + patten +
               " | grep -v grep | awk '{print $1}' | xargs kill -9";
  putenv("LD_LIBRARY_PATH=/lib");
  system(cmd.c_str());
  putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
}

/*1. ps -ef | grep patten
 * 2. 找到进程号，kill -9 xxx
 * */
bool Shell::IsArm() {
  string result;
  ExecCmdWithResultNoEndl("arch", result);
  if (result.find("arm") != string::npos) {
    return true;
  }
  return false;
}

bool Shell::ProcessExist(const string &process) {
  string result;
  string cmd = "ps -ef | grep " + process + " | grep -v \"grep\"";
  ExecCmdWithResultOriginal(cmd, result);
  if (result.size() > 0) {
    Errorf("result:%s", result.c_str());
    return true;
  }
  return false;
}

int Shell::ProcessId(const string &process) {
  string result;
  string cmd = "ps -ef | grep " + process + " | grep -v \"grep\"";
  ExecCmdWithResultOriginal(cmd, result);
  if (result.size() > 0) {
    Errorf("result:%s", result.c_str());
    vector<string> s = String::Split(result, " ");
    if (s.size() == 0) {
      Errorf("ProcessId none");
      return -1;
    }
    int id = String::DecStringToInt(s[0]);
    if (id == 0) {
      id = String::DecStringToInt(s[1]);
    }

    Errorf("Process %s id:%d", process.c_str(), id);
    return id;
  }
  return -1;
}