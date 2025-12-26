#include "common/system.h"

#include <stdlib.h>
#include <string.h>
#include <sys/statfs.h>

#include <fstream>
#include <iostream>

#include "common/file.h"
#include "common/shell.h"

using namespace std;
// example: ��ȡ1024KB��"M"��λ�´�С float storage = FormatBlockSize(1024, "M");
float FormatBlockSize(const string &src, const string &unit) {
  float fSrc = atof(src.c_str());
  // float fSrc = atol(src.c_str());
  if (unit == "G") {
    return (fSrc / 1024 / 1024);
  } else if (unit == "M") {
    return (fSrc / 1024);
  } else if (unit == "K") {
    return (fSrc);
  } else {
    return -1.0;
  }
}

string System::GetMachineType() {
  std::string archResult;
  Shell::ExecCmdWithResultOriginal("uname -a", archResult);
  if (archResult.find("FAU-C3000-CN") != std::string::npos) {
    archResult = "FAU-C3000-CN";
    return "FAU-C3000-CN";
  }
  if (File::Exist("/dev/fb0")) {
    return "XBM";
  } else if ((File::Exist("/dev/i2c-1")) && (File::Exist("/dev/i2c-2")) && (File::Exist("/dev/i2c-3")) && !(File::Exist("/dev/i2c-1"))) {
    return "RBC02-PHX-CN";
  } else if (File::Exist("/dev/i2c-1") && !File::Exist("/dev/i2c-0")) {
    return "FSU-AGO1";
  } else if (File::Exist("/dev/i2c-5")) {
    return "RBC02-PRO";
  } else if (File::Exist("/dev/i2c-2")) {
    return "RBC02-PHX";
  } else if (!File::Exist("/dev/i2c-2") && File::Exist("/dev/i2c-0")) {
    return "RBC02";
  }
  return "RBA02";
}

void System::SetSystemFile() {
  if (GetMachineType() == "RBC02") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult("echo 1 > /sys/class/gpio/gpio173/value");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowC02,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "RBA02") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_A02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult("echo 1 > /sys/class/gpio/gpio205/value");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowA02,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "RBC02-PHX") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowC02-PHX,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "RBC02-PRO") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowC02-PRO,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "FSU-AGO1") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=FSU-AGO1,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "RBC02-PHX-CN") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowC02-PHX-CN,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  } else if (GetMachineType() == "FAU-C3000-CN") {
    Shell::ExecCmdWithoutResult(
        "cp /xbrother/app/xweb/config/menu/navmenu_C02.js "
        "/xbrother/app/xweb/config/menu/navmenu.js");
    Shell::ExecCmdWithoutResult(
        "sed -i \"s/HARDWARE=.*,AU/HARDWARE=rainbowC02-PHX-CN,AU/g\" "
        "/xbrother/app/syswatch/config.ini");
  }
}

float System::AvailableStorage(const string &mount, const string &unit) {
  string result = "";
  Shell::ExecCmdWithResultOriginal(
      "df -k | grep " + mount + " | awk '{print $4}'", result);
  if (!result.empty()) {
    return FormatBlockSize(result, unit);
  } else {
    return -1.0;
  }
}

float System::AvalableDiskSpace(const char *mount, char unit) {
  struct statfs diskInfo;
  statfs(mount, &diskInfo);
  unsigned long long availableDisk = diskInfo.f_bavail * diskInfo.f_bsize;
  switch (unit) {
    case 'G':
      return float(availableDisk >> 30);
    case 'M':
      return float(availableDisk >> 20);
    default:
      return float(availableDisk >> 10);
  }
}
