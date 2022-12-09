#include "lecsParse.h"

namespace xbrother {
    bool lecsParse::validateFormat() {
        if (!parse_->valiSheetName(vector< string > {"设备信息表", "测点表_读", "测点表_写"})) {
            return false;
        }
        if (!parse_->valiSheetSize(3)) {
            return false;
        }
        return true;
    }

    shared_ptr<templateManage> lecsParse::parse() {
        baseInfo info;
        Spots r;
        Header hr;
        Header hw;
        Spots w;
        if (!parse_->parseBaseInfo(info)) {
            return nullptr;
        }
        if (!parse_->parseReadSpot(r, hr)) {
            return nullptr;
        }
        if (!parse_->parseWriteSport(w, hw)) {
            return nullptr;
        }
        commands command;
        return shared_ptr<templateManage>(new templateManage(move(r), move(w), move(info), move(hr), move(hw), move(command)));
    }

} // namespace xboard