#include "modbusParse.h"
#include <algorithm>
#include <iostream>

using namespace std;

namespace xbrother
{
bool modbusParse::validateFormat() {
    if (parse_->valiSheetName(vector<string>{"设备信息表", "测点表_读", "测点表_写","命令表", "测点表_读-SOE"})) {
        return true;
    }
    return false;
}

shared_ptr<templateManage> modbusParse::parse(){
    baseInfo info;
    Spots r;
    Header hr;
    Header hw;
    Spots w;
    if (!parse_->parseBaseInfo(info)) {
        return shared_ptr<templateManage>();
    }
    if (!parse_->parseReadSpot(r,hr)) {
        return shared_ptr<templateManage>();
    }
    if (!parse_->parseWriteSport(w,hw)) {
        return shared_ptr<templateManage>();
    }
    commands command;
    if(!parse_->parseCommand(command)){
        return nullptr;
    }
    return shared_ptr<templateManage>(new templateManage(std::move(r),
        std::move(w),std::move(info),std::move(hr),std::move(hw),std::move(command)));
}
} // namespace xboard
