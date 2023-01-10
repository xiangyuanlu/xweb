//
// Created by chenjiachuan on 2019/6/25.
//
//4则运算符
#ifndef XBOARD2_PARSE_ARIFMETIC_H
#define XBOARD2_PARSE_ARIFMETIC_H

#include <vector>
#include <string>
#include "template/templateManage.h"
#include "parse_param.h"

using namespace std;

namespace xbrother {
    namespace convert {

        class arifmeticParse {
        public:
            static void parse(const string &strCode, std::vector<converValue> &values, shared_ptr<xbrother::templateManage> templateData);
        };
    }
}

#endif //XBOARD2_PARSE_ARIFMETIC_H
