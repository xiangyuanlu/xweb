#ifndef XWEB_TYPEDEF_H
#define XWEB_TYPEDEF_H

/*typedef.h
 * description：包含一些常用的头文件，定义非业务型的类型，可充分将common模块解耦成通用模块，适用于其他应用开发*/

#include <string.h>
#include <string>
#include <map>
#include <vector>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unordered_map>

using namespace std;

enum E_ERROR {
    ERROR_NONE = 0,

    ERROR_PARAM_ERROR,

    ERROR_OPEN_FAIL,
    ERROR_READ_FAIL,
    ERROR_WRITE_FAIL,
    ERROR_FILE_NOT_EXIST,
    ERROR_FILE_CHECK_FAILED,

    ERROR_DB_WRITE_FAIL,
    ERROR_DB_READ_FAIL,
    ERROR_DB_DELETE_FAIL,

    ERROR_AUTH_FAILED,
    ERROR_AUTH_UNAUTHORIZED,
    ERROR_CHANGE_PASSWORD_FAILED,

    ERROR_CONNECT_TIMEOUT,
    ERROR_CONNECT_FAIL,

    ERROR_NTP_UPDATE_FAIL,

    ERROR_DEVICE_REMOVE_FAIL,

    ERROR_DRIVER_MV_FAIL,
    ERROR_DRIVER_REMOVE_FORBIDDEN,
    ERROR_DRIVER_REMOVE_FAIL,

    ERROR_MV_PROTOFILE_FAIL,
    ERROR_DELETE_PROTOFILE_FAIL,
    ERROR_DELETE_PLUGINFILE_FAIL,
    ERROR_REMOVE_PROTOFILE_FAIL,
    ERROR_REMOVE_PLUGINFILE_FAIL,

    ERROR_CACHE_SPOTS,

    ERROR_TEMPATE_ERROR,

    ERROR_XBOARD_RESP_FAIL,

    ERROR_UNKNOWN = 99
};

struct ErrorStringTable {
    int code;
    const char* str;
};

static const ErrorStringTable ErrorString[] = {
        {ERROR_NONE, "Succeed"},
        {ERROR_PARAM_ERROR, "Param error"},

        {ERROR_OPEN_FAIL, "Open fail"},
        {ERROR_READ_FAIL, "Read fail"},
        {ERROR_WRITE_FAIL, "Write fail"},
        {ERROR_FILE_NOT_EXIST, "File not exist"},
        {ERROR_FILE_CHECK_FAILED, "File check fail"},
        {ERROR_REMOVE_PLUGINFILE_FAIL, "remove plugin file fail"},
        {ERROR_REMOVE_PROTOFILE_FAIL, "remove protofile  fail"},
        {ERROR_DELETE_PLUGINFILE_FAIL, "delete pluginfile  fail"},
        {ERROR_DELETE_PROTOFILE_FAIL, "delete protofile  fail"},
        {ERROR_MV_PROTOFILE_FAIL, "move protofile  fail"},

        {ERROR_DB_WRITE_FAIL, "Db write fail"},
        {ERROR_DB_READ_FAIL, "Db read fail"},
        {ERROR_DB_DELETE_FAIL, "Db delete fail"},

        {ERROR_AUTH_FAILED, "Auth failed"},
        {ERROR_AUTH_UNAUTHORIZED, "Auth unauthorized"},
        {ERROR_CHANGE_PASSWORD_FAILED, "Change passwd fail"},

        {ERROR_CONNECT_TIMEOUT, "Connect Timeout"},
        {ERROR_CONNECT_FAIL, "Connect Fail"},

        {ERROR_NTP_UPDATE_FAIL, "Ntp update fail"},

        {ERROR_DEVICE_REMOVE_FAIL, "Device remove fail"},

        {ERROR_DRIVER_MV_FAIL, "Driver move fail"},
        {ERROR_DRIVER_REMOVE_FORBIDDEN, "Driver remove forbidden"},
        {ERROR_DRIVER_REMOVE_FAIL, "Driver remove fail"},

        {ERROR_CACHE_SPOTS, "Cache driver spots fail"},

        {ERROR_TEMPATE_ERROR, "template error"},

        {ERROR_XBOARD_RESP_FAIL, "xboard response error"},

        {ERROR_UNKNOWN, "Unknown"},
};

#endif
