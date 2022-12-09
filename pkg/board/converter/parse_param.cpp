//
// Created by chenjiachuan on 2019/6/24.
//

#include "parse_param.h"
#include "common/log.h"
#include "Poco/RegularExpression.h"
#include "lib/util/strings.h"

using namespace xbrother;
using namespace Poco;
using namespace std;
using namespace xbrother::util;
using namespace xbrother::publisher;

namespace xbrother {
    namespace convert {
        void paramParse::replate(string &expression, const string &reName, const string &value) {
            RegularExpression reg(reName);
            RegularExpression::Match pos;
            if (reg.match(expression, pos, 0)) {
                expression.replace(pos.offset, pos.length, value);
                Debugf("replate expression reName:%s value:%s expression:%s", reName.c_str(), value.c_str(), expression.c_str());
            }
        }

        int paramParse::getParamIndex(const string paramName) {
            RegularExpression reg("[0-9]+");
            string index;
            reg.extract(paramName, index);
            return Stoi<int>(index);
        }

        shared_ptr<ISpotInfo> paramParse::getParamValue(const string paramName, list<shared_ptr<xbrother::publisher::ISpotInfo>> &infos) {
            for (auto &spot : infos) {
                int index = getParamIndex(paramName);
                if (spot->GetID() == index) {
                    Debugf("paramParse getParamValue paramName:%s index:%d spotID:%d", paramName.c_str(), index, spot->GetID());
                    return spot;
                }
            }
            return nullptr;
        }

        void paramParse::parse(vector<converValue> &params, string code, shared_ptr<templateManage> templateData) {
            RegularExpression reg("y[0-9][0-9]{0,}");
            RegularExpression::Match pos;
            int n = 1;
            int offset = 0;
            while (n) {
                n = reg.match(code, offset, pos);
                string argsName;
                reg.extract(code, offset, argsName);
                if (argsName == "") {
                    return;
                }
                converValue value;
                value.paramName = argsName;
                //根据参数据获取顷参数类型
                int spotSize = templateData->getReadLineNum();
                int index = getParamIndex(argsName);
                for (int i = 0; i < spotSize; i++) {
                    auto sp = templateData->GetReadSpot(i);
                    if (sp->ID() == index) {
                        if (sp->ValueType() == "int") {
                            value.type = converValue::INT;
                        } else if (sp->ValueType() == "string") {
                            value.type = converValue::STRING;
                        } else {
                            value.type = converValue::FLOAT;
                        }
                        break;
                    }
                }
                Debugf("parse paramName:%s -- code:%s -- type:%d", argsName.c_str(), code.c_str(), value.type);
                params.push_back(value);
                offset = pos.offset + pos.length;
            }
        }

    }
}

