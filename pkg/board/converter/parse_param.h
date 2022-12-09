//
// Created by chenjiachuan on 2019/6/21.
//

#ifndef XBOARD2_PARSE_PARAM_H
#define XBOARD2_PARSE_PARAM_H

#include <vector>
#include <string>
#include "template/templateManage.h"
#include "lib/types/publisher.h"
#include <memory>

using namespace std;

namespace xbrother {
    namespace convert {
        class converValue {
        public:
            enum paramType {
                INT = 0, FLOAT = 1, STRING = 2
            };
            paramType type; //参数类别
            string paramName; //参数名
            shared_ptr<xbrother::publisher::ISpotInfo> spotInfo_; //参数具体的值
        };

//具体的参数约定
        class paramParse {
        public:
            //解析表达式中的参数
            static void parse(std::vector<converValue> &params, string code, shared_ptr<xbrother::templateManage> templateData);

            static void replate(string &expression, const string &reName, const string &value);

            //根据参数名解析出具体的值
            //paramName => p1
            //paramName => p2
            //paramName => p3
            static shared_ptr<xbrother::publisher::ISpotInfo> getParamValue(const string paramName, std::list<shared_ptr<xbrother::publisher::ISpotInfo>> &infos);

        private:
            //获取参数的下标
            static int getParamIndex(const string paramName);
        };

    }
}
#endif //XBOARD2_PARSE_PARAM_H
