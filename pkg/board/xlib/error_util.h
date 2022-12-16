#ifndef XBAT_UTILS_H
#define XBAT_UTILS_H
#include <string.h>
#include "typedef.h"
using namespace std;

enum E_ALARM_TYPE {
    //0x00，内阻告警
    ALARM_R_CHANGE_TOO_LARGE = 0,
    ALARM_R_EQUILIBRIUM_TOO_LARGE,

    //0x20 电压告警
    ALARM_V_CHANGE_TOO_LARGE = 0x20, //电压
    ALARM_V_FC_TOO_LARGE, //浮充电压过大
    ALARM_V_FC_TOO_SMALL, //浮充电压过小
    ALARM_V_CHARGE_TOO_LARGE, //充电电压过大
    ALARM_V_EQUILIBRIUM_TOO_LARGE,//电压均衡度过大
    ALARM_V_GROUP_TOO_LARGE,//组电压过大
    ALARM_V_GROUP_TOO_SMALL,//组电压过小

    //0x40 温度告警
    ALARM_T_BATTERY_TOO_LARGE = 0x40,
    ALARM_T_BATTERY_TOO_SMALL,
    ALARM_T_ENV_TOO_LARGE,
    ALARM_T_ENV_TOO_SMALL,

    //0x60 电流告警
    ALARM_I_CHANGE_TOO_LARGE = 0x60,

    //0x80 通讯异常
    ALARM_COMMUNICATION_EXCEPTION = 0x80
};


string GetAlarmString(E_ALARM_TYPE eAlarmType);
string GetErrorString(E_ERROR eError);

#endif