#ifndef XBOARD2_B2_PARSER_H
#define XBOARD2_B2_PARSER_H

#include <vector>
#include <string>
#include <typeinfo>
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"
#include "hex_parser.h"
#include "lib/util/strings.h"
#include "common/log.h"
#include "lib/types/error_code.h"

namespace xbrother {
    namespace parser {

        template <typename T, typename F, typename E=EBigEndial<T, F>, typename D=DBigEndial<T, F>>
        class b230Parser {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                F value = xbrother::util::Stoi<F>(data);
                E a;
                result tmpValue;
                a(value, tmpValue);
                //转为字符表现
                res.clear();
                res.reserve(tmpValue.size());
                for (auto b:tmpValue) {
                    res.push_back(((b >> 4) & 0x0F) | 0x30);
                    res.push_back((b & 0x0F) | 0x30);
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &res) {
                bytes buf(sizeof(T));
                for (auto i = 0; i < sizeof(T); i++) {
                    buf[i] = ((data[2 * i] << 4) & 0xF0) | (data[2 * i + 1] & 0x0F);
                    //0x31323334
                    //0x1234
                }
                F value;
                D dcode;
                res = dcode(buf);
                return 0;
            }
        };

        class B230CommParse {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                return 0;
            }

            static int decodeBSInt(const bytes &data, const extParams &params, commResult &res) {
                switch (data.size()) {
                    case 2: {
                        return b230Parser<int8_t, int8_t>::decode(data, params, res);
                    }
                    case 4: {
                        return b230Parser<int16_t, int16_t>::decode(data, params, res);
                    }
                    case 8: {
                        return b230Parser<int32_t, int32_t>::decode(data, params, res);
                    }
                    case 16: {
                        return b230Parser<int64_t, int64_t>::decode(data, params, res);
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            static int decodeBUInt(const bytes &data, const extParams &params, commResult &res) {
                switch (data.size()) {
                    case 2: {
                        return b230Parser<uint8_t, uint8_t>::decode(data, params, res);
                    }
                    case 4: {
                        return b230Parser<uint16_t, uint16_t>::decode(data, params, res);
                    }
                    case 8: {
                        return b230Parser<uint32_t, uint32_t>::decode(data, params, res);
                    }
                    case 16: {
                        return b230Parser<uint64_t, uint64_t>::decode(data, params, res);
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            static int decodeLSInt(const bytes &data, const extParams &params, commResult &res) {
                if (!validateData.validate(data)) {
                    return P_FUNC_DATA_ERROR;
                }
                switch (data.size()) {
                    case 2: {
                        return b230Parser<int8_t, int8_t, ELigEndial<int8_t, int8_t>, DLigEndial<int8_t, int8_t >>::decode( data, params, res);
                    }
                    case 4: {
                        return b230Parser<int16_t, int16_t, ELigEndial<int16_t, int16_t>, DLigEndial<int16_t, int16_t >>::decode( data, params, res);
                    }
                    case 8: {
                        return b230Parser<int32_t, int32_t, ELigEndial<int32_t, int32_t>, DLigEndial<int32_t, int32_t >>::decode( data, params, res);
                    }
                    case 16: {
                        return b230Parser<int64_t, int64_t, ELigEndial<int64_t, int64_t>, DLigEndial<int64_t, int64_t >>::decode( data, params, res);
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }

            static int decodeLUInt(const bytes &data, const extParams &params, commResult &res) {
                switch (data.size()) {
                    case 2: {
                        return b230Parser<uint8_t, uint8_t, ELigEndial<uint8_t, uint8_t>, DLigEndial<uint8_t, uint8_t >>::decode( data, params, res);
                    }
                    case 4: {
                        return b230Parser<uint16_t, uint16_t, ELigEndial<uint16_t, uint16_t>, DLigEndial<uint16_t, uint16_t >>::decode( data, params, res);
                    }
                    case 8: {
                        return b230Parser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>, DLigEndial<uint32_t, uint32_t >>::decode( data, params, res);
                    }
                    case 16: {
                        return b230Parser<uint64_t, uint64_t, ELigEndial<uint64_t, uint64_t>, DLigEndial<uint64_t, uint64_t >>::decode( data, params, res);
                    }
                    default:
                        return P_FUNC_DATA_LEN;
                }
            }
        };

//16进制字符串转换
        class B30BStrParser {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                for (auto i = 0; i < data.size() / 2; i++) {
                    res.push_back(((data[2 * i] << 4) & 0xF0) | (data[2 * i + 1] & 0x0F));
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &res) {
                string value;
                //一位变两位
                for (auto b:data) {
                    value.push_back(((b >> 4) & 0x0F) | 0x30);
                    value.push_back((b & 0x0F) | 0x30);
                }
                res = value;
                return 0;
            }
        };

        class BB30StrParser {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                res.clear();
                res.reserve(data.size() * 2);
                for (auto b:data) {
                    res.push_back(((b >> 4) & 0x0F) | 0x30);
                    res.push_back((b & 0x0F) | 0x30);
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &res) {
                string value;
                for (auto i = 0; i < data.size() / 2; i++) {
                    value.push_back(((data[2 * i] << 4) & 0xF0) | (data[2 * i + 1] & 0x0F));
                }
                res = value;
                return 0;
            }
        };

        class AsciiToHexParser {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                //string value;
                for (auto i = 0; i < data.size() / 2; i++) {
                    int high = data[2 * i], low = data[2 * i + 1];
                    if (high >= 0x30 && high <= 0x39) {
                        high = high - 0x30;
                    } else if (high >= 0x41 && high <= 0x46) {
                        high = high - 0x41 + 10;
                    }
                    if (low >= 0x30 && low <= 0x39) {
                        low = low - 0x30;
                    } else if (low >= 0x41 && high <= 0x46) {
                        low = low - 0x41 + 10;
                    }

                    res.push_back(((high << 4) & 0xF0) | (low & 0x0F));
                }
                //res = value;
                return 0;
            }
            static int decode(const bytes &data, const extParams &params, commResult &res) {
                return 0;
            }
        };

        class HEXB30StrParser {
        public:
            static int encode(const param &data, const extParams &params, result &res) {
                res.clear();
                res.reserve(data.size() * 2);
                for (auto b:data) {
                    if (b >= 0x41 && b <= 0x46) {
                        res.push_back(b - 0x07);
                    }
                    if (b >= 0x61 && b <= 0x66) {
                        res.push_back(b - 0x27);
                    } else {
                        res.push_back(b);
                    }
                }
                return 0;
            }

            static int decode(const bytes &data, const extParams &params, commResult &res) {
                string value;
                for (auto b:data) {
                    if (b < 0x3A) {
                        value.push_back(b);
                    } else {
                        value.push_back(b + 0x07);
                    }
                }
                res = value;
                return 0;
            }
        };
    }
}
#endif //XBOARD2_B2_PARSER_H
