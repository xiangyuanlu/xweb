#ifndef XBOARD_JKQFLOAT_H
#define XBOARD_JKQFLOAT_H

#include <vector>
#include <string>
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"
#include "common/log.h"
#include "lib/util/strings.h"
#include "Poco/String.h"
#include "Poco/NumberFormatter.h"
#include "Poco/Format.h"
#include "Poco/Bugcheck.h"
#include "lib/types/error_code.h"

namespace xbrother {
    namespace parser {
        class jkQFloatParser {
        public:
            static int encode(const param &data, const extParams &params, result &result) {
                try {
                    result.resize(3);
                    string strValue;
                    if (data[0] == '-') {
                        strValue = data.substr(1, data.size());
                    }
                    string::size_type n = strValue.find(".");
                    strValue = strValue.replace(n, n, "");
                    int16_t targetValue = xbrother::util::Stoi<int16_t>(strValue);
                    //取第一个字节，低8位
                    result[0] = getValueByBits(0, 7, targetValue);
                    //取第二个字节高7位
                    int8_t mValue = getValueByBits(8, 15, targetValue);
                    //取符号值
                    int8_t signValue = 0;
                    if (data[0] == '-') {
                        signValue = 1;
                        //设置符号位为负
                        SetCommBit(mValue, 7, true);
                    } else {
                        //设置符号位为正
                        SetCommBit(mValue, 7, false);
                    }
                    //设置第二个字节
                    result[1] = mValue;
                    string numContext = data.substr(data.find(".") + 1, data.size());
                    int num = numContext.size();
                    //计算小数点位数
                    result[2] = 0;
                    if (num == 2) {
                        result[2] = 1;
                    }
                    return 0;
                } catch (...) {
                    Errorf("jKQFloatParse encode fail");
                    return P_FUNC_PARAM_ERROR;
                }
            }

            static int decode(const bytes &data, const extParams &params, commResult &result) {
                if (data.size() != 3) {
                    Errorf("jkqFloat Parser param faild");
                    return P_FUNC_DATA_LEN;
                }
                try {
                    int16_t value = 0;
                    float targetValue = 0;
                    value = data[0] | ((data[1] & 0x7F) << 8);
                    int8_t signValue = 1;
                    //取符号位
                    if ((data[1] & 0x80) == 0x80) { //表示负
                        signValue = -1;
                    }
                    if (data[2] == 0x01) {
                        targetValue = value * 0.01 * signValue;
                    } else {
                        targetValue = value * 0.1 * signValue;
                    }
                    result = targetValue;
                    return 0;
                } catch (...) {
                    Errorf("doceode JKQFloat30 fail");
                    return P_FUNC_DATA_ERROR;
                }
            }
        };
    }
}
#endif //XBOARD_JKQFLOAT_H
