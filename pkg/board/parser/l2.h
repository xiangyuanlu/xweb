#ifndef XBOARD2_L2_H
#define XBOARD2_L2_H

#include <vector>
#include <string>
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"
#include "common/log.h"
#include "lib/util/strings.h"
#include "lib/types/error_code.h"

namespace xbrother {
    namespace parser {
        template <typename T, typename F>
        class L2Parser {
        public:
            static int decodeUnsigned(const bytes &data, const extParams &params, commResult &result) {
                result = DLittleEndialByte2<T, F>(data);
                return 0;
            }

            static int encodeUnsigned(const param &data, const extParams &params, result &result) {
                T value = xbrother::util::Stoi<T>(data);
                switch (sizeof(T)) {
                    case 2: {
                        EBigEndial<T, F> a;
                        a(value, result);
                        return 0;
                    }
                    case 4: {
                        F tmp = ((value & 0xFFFF0000) >> 16) + ((value & 0xFFFF) << 16);
                        EBigEndial<T, F> a;
                        a(tmp, result);
                        return 0;
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            //有符号解码方式
            static int decodeSigned(const bytes &data, const extParams &params, commResult &result) {
                T value = DLittleEndialByte2<T, F>(data);
                result = value;
                switch (sizeof(T)) {
                    case 2: {
                        if (GetCommBit(value, sizeof(T)*8 - 1)) {
                            result = (~value + 1 & 0x7FFF) * -1;
                            return 0;
                        }
			return 0;
                    }
                    case 4: {
                        if (GetCommBit(value, sizeof(T)*8 - 1)) {
                            result = (~value + 1 & 0x7FFFFFFF) * -1;
                            return 0;
                        }
			return 0;
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            //有符号编码
            static int encodeSigned(const param &data, const extParams &params, result &result) {
                F value = xbrother::util::Stoi<F>(data);
                switch (sizeof(F)) {
                    case 2: {
                        if (GetCommBit(value, sizeof(T) - 1)) {
                            auto tmp = (~value + 1 & 0x7FFF) * -1;
                            EBigEndial<T, F> a;
                            a(tmp, result);
                            return 0;
                        }
                        EBigEndial<T, F> a;
                        a(value, result);
                        return 0;
                    }
                    case 4: {
                        if (GetCommBit(value, sizeof(T) - 1)) {
                            value = (~value + 1 & 0x7FFFFFFF) * -1;
                        }
                        value = ((value & 0xFFFF0000) >> 16) + ((value & 0xFFFF) << 16);
                        EBigEndial<T, F> a;
                        a(value, result);
                        return 0;
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            //编码float
            static int encodeFloat(const param &data, const extParams &params, result &result) {
                F value = xbrother::util::Stoi<F>(data);
                EBigEndial<T, F> a;
                a(value, result);
                return 0;
            }

            static int decodeFloat(const bytes &data, const extParams &params, commResult &result) {
                //按两个字节交换字节序
                bytes tempData(4);
                tempData[0] = data[2];
                tempData[1] = data[3];
                tempData[2] = data[0];
                tempData[3] = data[1];
                DBigEndial<T, F> d;
                result = d(tempData);
                return 0;
            }
        };
    }
}

#endif //XBOARD2_L2_H
