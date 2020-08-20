#include <iostream>
#include <fstream>

#include "shell_util.h"

using namespace std;

E_ERROR  writeSystemCmdWithResultOriginal(const string &cmd, string &result) {
    FILE *stream = NULL;
    stream = popen(cmd.c_str(), "r"); //以只读方式打开
    if (stream == NULL) { //判断是否打开失败
        return ERROR_READ_FAIL;
    }

    char buffer[1024];
    memset(buffer, 0, sizeof(buffer));
    while (fgets(buffer, sizeof(buffer), stream) != NULL) { //循环读取
        result += buffer;
        memset(buffer, 0, sizeof(buffer));
    }

    pclose(stream);
    return ERROR_NONE;
}
//输出结果去掉\n，适合于命令执行结果只有单行
E_ERROR  writeSystemCmdWithResultNoEndl(const string &cmd, string &result) {
    FILE *stream = NULL;
    stream = popen(cmd.c_str(), "r"); //以只读方式打开
    if (stream == NULL) { //判断是否打开失败
        return ERROR_READ_FAIL;
    }

    char buffer[1024];
    memset(buffer, 0, sizeof(buffer));
    while (fgets(buffer, sizeof(buffer), stream) != NULL) { //循环读取
        if (buffer[strlen(buffer) - 1] == '\n') {
            buffer[strlen(buffer) - 1] = '\0';
        }
        result += buffer;
        memset(buffer, 0, sizeof(buffer));
    }

    pclose(stream);
    return ERROR_NONE;
}

void writeSystemCmdWithoutResult(const string &cmd) {
    system(cmd.c_str());
}
