//
// Created by chenjiachuan on 2019/6/25.
//
#include "parse_arifmetic.h"


using namespace std;
using namespace xbrother;

namespace xbrother {
    namespace convert {
        void arifmeticParse::parse(const string &strCode, vector<converValue> &values, shared_ptr<templateManage> templateData) {
            paramParse::parse(values, strCode, templateData);
        }
    }
}

