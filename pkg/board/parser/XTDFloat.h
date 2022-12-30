#ifndef PARSER_XTDFLOAT_H
#define PARSER_XTDFLOAT_H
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
        class xtdFloatParser {
        public:
            static int encode(const param &data, const extParams &params, result &result) {
                    //暂时无需发控制命令
                    return 0;
                }

            static int decode(const bytes &data, const extParams &params, commResult &result) {
                if (data.size() != 4) {
                    Errorf("xtdFloat Parser param faild");
                    return P_FUNC_DATA_LEN;
                } else {
                    int32_t value = 0;
                    float targetValue = 0;
                    value = ((int32_t) data[1] << 16) + ((int32_t) data[2] << 8) + (int32_t) data[3];
                    int8_t signValue = (data[0] & 0x80) ? -1 : 1;
                    int8_t signExp = (data[0] & 0x40) ? -1 : 1;//阶码符号位
                    int exp = data[0] & 0x3F; //阶码
                    if (signExp == 1) {
                        targetValue = (float) (value << exp);
                    } else {
                        targetValue = (float) (value >> exp);
                        float tail = (float) (value & (value << (32 - exp) >> (32 - exp)));  //小数部分
                        while (1) {
                            if (tail >= 1) {
                                tail *= 0.1;
                            } else {
                                break;
                            }
                        }
                        Errorf("xtdFloatParser 1targetValue:%f",targetValue);
                        Errorf("xtdFloatParser tail:%f",tail);
                        targetValue += tail;
                    }
                    Errorf("xtdFloatParser targetValue:%f",targetValue);
                    result = targetValue;
                    return 0;
                }
            }
        };
    }   //NAMESPACE parser
}
#endif //PARSER_XTDFLOAT_H
