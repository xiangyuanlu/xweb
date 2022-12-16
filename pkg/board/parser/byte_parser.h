#ifndef XBOARD2_BYTE_PARSER_H
#define XBOARD2_BYTE_PARSER_H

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
        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class byteParser {
        public:
            static int encode(const param &data, const extParams &params, result &result) {
                F value = xbrother::util::Stoi<F>(data);
                E a;
                a(value, result);
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &result) {
                D d;
                result = d(data);
                return 0;
            }
        };
		// 只解析低8位数据，有符号
        template <typename T, typename F, typename D=NLDBigEndial<T, F>>
        class byteNL16Parse{
        public:
            static int decode(const bytes &data, const extParams &params, commResult &result1){
                D d;
                result1 = d(data);
                return 0;
            }
        };
        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class byteSingleHighBParser {
        public:
            static int encode(const param &data, const extParams &params, result &result) {
                F value = xbrother::util::Stoi<F>(data);
                E a;
                if (value < 0) {
                    value = ~value + 1;
                    a(value, result);
                    result[0] |= 0x80;
                } else {
                    a(value, result);
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &result) {
                D d;
                if ((data[0] & 0x80) == 0x80) { //表示负
                    bytes tmp(data.begin(), data.end());
                    tmp[0] &= 0x7F;
                    result = d(tmp) * -1;
                } else {
                    result = d(data);
                }
                return 0;
            }
        };

        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class byteSingleHighLParser {
        public:
            static int encode(const param &data, const extParams &params, result &result) {
                F value = xbrother::util::Stoi<F>(data);
                E a;
                if (value < 0) {
                    value = ~value + 1;
                    a(value, result);
                    result[result.size() - 1] |= 0x80;
                } else {
                    a(value, result);
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &result) {
                D d;
                if ((data[data.size() - 1] & 0x80) == 0x80) { //表示负
                    bytes tmp(data.begin(), data.end());
                    tmp[tmp.size() - 1] &= 0x7F;
                    result = d(tmp) * -1;
                } else {
                    result = d(data);
                }
                return 0;
            }
        };

        //TODO
        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class BitField {
        public:
            static int encodeBitField(const param &data, const extParams &params, result &result) {
                T value = xbrother::util::Stoi<T>(data);
                E a;
                a(value, result);
                return 0;
            }

            static int decodeBitField(const bytes &data, const extParams &params, commResult &res) {
                D d;
                T value = d(data);
                try {
                    auto ps = xbrother::util::Split("-", params);
                    int start = std::stoi(ps[0]);
                    int end = std::stoi(ps[1]);
                    res = getValueByBits(start, end, value);
                    return 0;
                } catch (...) {
                    Errorf("LBitByte stoi offset error extParam:%s", params.c_str());
                    res = 0;
                    return P_FUNC_PARAM_ERROR;
                }
            }
        };

        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class Bit {
        public:
            static int encodeBit(const param &data, const extParams &params, result &result) {
                T value = xbrother::util::Stoi<T>(data);
                E a;
                a(value, result);
                return 0;
            }

            static int decodeBit(const bytes &data, const extParams &params, commResult &res) {
                D d;
                T value = d(data);
                try {
                    int offset = stoi(params);
                    res = GetCommBit(value, offset);
                    return 0;
                } catch (...) {
                    Errorf("LBitByte stoi offset error extParam:%s", params.c_str());
                    res = 0;
                    return P_FUNC_PARAM_ERROR;
                }
            }
        };

        //通用的不限大小的获取bit�?
        class CommBit {
        public:
            static int decodeBit(const bytes &data, const extParams &params, commResult &res) {
                try {
                    int offset = stoi(params);
                    switch (data.size()) {
                        case 1: {
                            return Bit<uint8_t, uint8_t>::decodeBit(data, params, res);
                        }
                        case 2: {
                            return Bit<uint16_t, uint16_t>::decodeBit(data, params, res);
                        }
                        case 4: {
                            return Bit<uint32_t, uint32_t>::decodeBit(data, params, res);
                        }
                        case 8: {
                            return Bit<uint64_t, uint64_t>::decodeBit(data, params, res);
                        }
                        default:
                            return P_FUNC_DATA_LEN;
                    }
                } catch (...) {
                    Errorf("LBitByte stoi offset error extParam:%s", params.c_str());
                    res = 0;
                    return P_FUNC_PARAM_ERROR;
                }
            }
        };

        class IsEqual {
        private:
            template <typename T, typename F>
            static int isEqual(const bytes &data, const extParams &params, const string &value, bool bigByteOrder) {
                T cmpValue = xbrother::util::Stoi<T>(value);
                commResult result;
                if (bigByteOrder) {
                    byteParser<T, F>::decode(data, params, result);
                } else {
                    byteParser<T, F, ELigEndial<T, F>,
                            DLigEndial<T, F>>::decode(data, params, result);
                }
                if (cmpValue == result.convert<T>()) {
                    return 1;
                }
                return 0;
            }

        public:
            static int decode(const bytes &data, const extParams &params, commResult &res) {
                try {
                    //IsEqual(155,B/L)
                    auto ps = xbrother::util::Split(",", params);
                    //默认为大端序
                    bool bigByteOrer = true;
                    if (ps.size() > 1 && ps[1] == "L") {
                        bigByteOrer = false;
                    }
                    res = 0;
                    switch (data.size()) {
                        case 1: {
                            res = isEqual<uint8_t, uint8_t>(data, params, ps[0], bigByteOrer);
                            break;
                        }
                        case 2: {
                            res = isEqual<uint16_t, uint16_t>(data, params, ps[0], bigByteOrer);
                            break;
                        }
                        case 4: {
                            res = isEqual<uint32_t, uint32_t>(data, params, ps[0], bigByteOrer);
                            break;
                        }
                        case 8: {
                            res = isEqual<uint64_t, uint64_t>(data, params, ps[0], bigByteOrer);
                            break;
                        }
                        default:
                            return P_FUNC_DATA_LEN;
                    }
                    return 0;
                } catch (...) {
                    Errorf("isequit error extParam:%s", params.c_str());
                    return P_FUNC_PARAM_ERROR;
                }
            }
        };


        class CommBitField {
        public:
            static int decodeBit(const bytes &data, const extParams &params, commResult &res) {
                auto ps = xbrother::util::Split("-", params);
                //走bit流程
                if (params.find("-") == string::npos) {
                    return CommBit::decodeBit(data, params, res);
                }
                try {
                    int start = std::stoi(ps[0]);
                    int end = std::stoi(ps[1]);
                    switch (data.size()) {
                        case 1: {
                            DBigEndial<uint8_t, uint8_t> d;
                            uint8_t value = d(data);
                            res = getValueByBits(start, end, value);
                            return 0;
                        }
                        case 2: {
                            DBigEndial<uint16_t, uint16_t> d;
                            uint16_t value = d(data);
                            res = getValueByBits(start, end, value);
                            return 0;
                        }
                        case 4: {
                            DBigEndial<uint32_t, uint32_t> d;
                            uint32_t value = d(data);
                            res = getValueByBits(start, end, value);
                            return 0;
                        }
                        case 8: {
                            DBigEndial<uint64_t, uint64_t> d;
                            uint64_t value = d(data);
                            res = getValueByBits(start, end, value);
                            return 0;
                        }
                        default:
                            return P_FUNC_DATA_LEN;
                    }
                } catch (...) {
                    res = 0;
                    return P_FUNC_PARAM_ERROR;
                }
            }
        };
    }
}

#endif //XBOARD2_BYTE_PARSER_H
