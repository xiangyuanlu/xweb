#include "santakParse.h"

using namespace std;
namespace  xbrother
{
bool santakParse::validateFormat() {
    if (!parse_->valiSheetName(vector<string>{"设备信息表", "测点表_读", "测点表_写" })) {
        return false;
    }
    if (!parse_->valiSheetSize(3)) {
        return false;
    }
    return true;
}

shared_ptr<templateManage> santakParse::parse() {
    baseInfo info;
    Spots r;
    Header hr;
    Header hw;
    Spots w;
    if (!parse_->parseBaseInfo(info)) {
        return nullptr;
    }
    if (!parse_->parseReadSpot(r,hr)) {
        return nullptr;
    }
    if (!parse_->parseWriteSport(w,hw)) {
        return nullptr;
    }
    commands command;
    if (!parse_->parseCommand(command)) {
        return nullptr;
    }
    return shared_ptr<templateManage>(new templateManage(std::move(r),
        std::move(w),std::move(info),std::move(hr),std::move(hw),std::move(command)));
}
} // namespace xboard