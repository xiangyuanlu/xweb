//
// Created by liuzheng on 2020/12/10.
//

#include "system_util.h"
#include "file_util.h"
#include "shell_util.h"

using  namespace std;

string getMachineType() {
    if (CanAccess("/dev/fb0")) {
        return "XBM";
    } else if (CanAccess("/dev/i2c-0")) {
        return "RBC02";
    }
    return "RBA02";
}

void setMenuFile() {
    if (getMachineType() == "RBC02") {
        writeSystemCmdWithoutResult("cp /xbrother/app/xweb/config/menu/navmenu_C02.js /xbrother/app/xweb/config/menu/navmenu.js");
    } else if (getMachineType() == "RBA02") {
        writeSystemCmdWithoutResult("cp /xbrother/app/xweb/config/menu/navmenu_A02.js /xbrother/app/xweb/config/menu/navmenu.js");
    } else {
        return;
    }
}