#ifndef SHELL_UTIL_H
#define SHELL_UTIL_H
/*shell_util.h
 * description: 用于系统命令的交互，执行系统命令，获取系统结果
 * * */
#include "typedef.h"

using namespace std;

//执行系统命令
void writeSystemCmdWithoutResult(const string &cmd);
E_ERROR writeSystemCmdWithResultOriginal(const string &cmd, string &result);
E_ERROR  writeSystemCmdWithResultNoEndl(const string &cmd, string &result);
#endif