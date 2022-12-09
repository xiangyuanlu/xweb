#ifndef XBOARD2_HEX_PARSER_H
#define XBOARD2_HEX_PARSER_H

#include <iostream>
#include <map>
#include <string>
#include <typeinfo>
#include <vector>

#include "Poco/Bugcheck.h"
#include "Poco/NumberFormatter.h"
#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/util/strings.h"
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"

namespace xbrother {
namespace parser {
class dataMap {
 public:
  dataMap() {
    for (int i = '0'; i <= '9'; i++) {
      datas[i] = 0;
    }
    for (int i = 'a'; i <= 'f'; i++) {
      datas[i] = 0;
    }
    for (int i = 'A'; i <= 'F'; i++) {
      datas[i] = 0;
    }
    datas[0x20] = 0;
  }

  //验证非0-9 a-f A-F的之前的字符
  bool validate(const bytes &data) {
    bool validata = true;
    std::for_each(data.begin(), data.end(), [this, &validata](char value) {
      if (datas.find(value) == datas.end()) {
        validata = false;
        return;
      }
    });
    return validata;
  }

  std::map<int, uint8_t> datas;
};

extern dataMap validateData;

template <typename T, typename F, typename E = EBigEndial<T, F>,
          typename D = DBigEndial<T, F>>
class hexParser {
 public:
  static int encode(const param &data, const extParams &params, result &res) {
    F value = xbrother::util::Stoi<F>(data);
    E a;
    result tmpValue;
    a(value, tmpValue);
    //转为字符表现
    std::for_each(tmpValue.begin(), tmpValue.end(), [&res](unsigned char &b) {
      res.push_back(Poco::NumberFormatter::formatHex(((b >> 4) & 0x0F))[0]);
      res.push_back(Poco::NumberFormatter::formatHex((b & 0x0F))[0]);
    });
    return 0;
  }

  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    if (!validateData.validate(data)) {
      return P_FUNC_DATA_ERROR;
    }
    poco_assert(data.size() % 2 == 0);
    bytes buf(sizeof(T));
    for (auto i = 0; i < sizeof(T); i++) {
      cbyte a = cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
      buf[i] = a;
    }
    F value;
    D dcode;
    res = dcode(buf);
    return 0;
  }
};

class hexCommParse {
 public:
  static int encode(const param &data, const extParams &params, result &res) {
    return 0;
  }

  static int decodeBSInt(const bytes &data, const extParams &params,
                         commResult &res) {
    if (!validateData.validate(data)) {
      return P_FUNC_DATA_ERROR;
    }
    switch (data.size()) {
      case 2: {
        return hexParser<int8_t, int8_t>::decode(data, params, res);
      }
      case 4: {
        return hexParser<int16_t, int16_t>::decode(data, params, res);
      }
      case 8: {
        return hexParser<int32_t, int32_t>::decode(data, params, res);
      }
      case 16: {
        return hexParser<int64_t, int64_t>::decode(data, params, res);
      }
      default:
        return P_FUNC_DATA_LEN;
    }
  }

  static int decodeLSInt(const bytes &data, const extParams &params,
                         commResult &res) {
    if (!validateData.validate(data)) {
      return P_FUNC_DATA_ERROR;
    }
    switch (data.size()) {
      case 2: {
        return hexParser<int8_t, int8_t, ELigEndial<int8_t, int8_t>,
                         DLigEndial<int8_t, int8_t>>::decode(data, params, res);
      }
      case 4: {
        return hexParser<int16_t, int16_t, ELigEndial<int16_t, int16_t>,
                         DLigEndial<int16_t, int16_t>>::decode(data, params,
                                                               res);
      }
      case 8: {
        return hexParser<int32_t, int32_t, ELigEndial<int32_t, int32_t>,
                         DLigEndial<int32_t, int32_t>>::decode(data, params,
                                                               res);
      }
      case 16: {
        return hexParser<int64_t, int64_t, ELigEndial<int64_t, int64_t>,
                         DLigEndial<int64_t, int64_t>>::decode(data, params,
                                                               res);
      }
      default:
        return P_FUNC_DATA_LEN;
    }
  }

  static int decodeBUInt(const bytes &data, const extParams &params,
                         commResult &res) {
    if (!validateData.validate(data)) {
      return P_FUNC_DATA_ERROR;
    }
    switch (data.size()) {
      case 2: {
        return hexParser<uint8_t, uint8_t>::decode(data, params, res);
      }
      case 4: {
        return hexParser<uint16_t, uint16_t>::decode(data, params, res);
      }
      case 8: {
        return hexParser<uint32_t, uint32_t>::decode(data, params, res);
      }
      case 16: {
        return hexParser<uint64_t, uint64_t>::decode(data, params, res);
      }
      default:
        return P_FUNC_DATA_LEN;
    }
  }

  static int decodeLUInt(const bytes &data, const extParams &params,
                         commResult &res) {
    if (!validateData.validate(data)) {
      return P_FUNC_DATA_ERROR;
    }
    switch (data.size()) {
      case 2: {
        return hexParser<uint8_t, uint8_t, ELigEndial<uint8_t, uint8_t>,
                         DLigEndial<uint8_t, uint8_t>>::decode(data, params,
                                                               res);
      }
      case 4: {
        return hexParser<uint16_t, uint16_t, ELigEndial<uint16_t, uint16_t>,
                         DLigEndial<uint16_t, uint16_t>>::decode(data, params,
                                                                 res);
      }
      case 8: {
        return hexParser<uint32_t, uint32_t, ELigEndial<uint32_t, uint32_t>,
                         DLigEndial<uint32_t, uint32_t>>::decode(data, params,
                                                                 res);
      }
      case 16: {
        return hexParser<uint64_t, uint64_t, ELigEndial<uint64_t, uint64_t>,
                         DLigEndial<uint64_t, uint64_t>>::decode(data, params,
                                                                 res);
      }
      default:
        return P_FUNC_DATA_LEN;
    }
  }
};

// 16进制字符串转换
class HBStrParser {
 public:
  static int encode(const param &data, const extParams &params,
                    result &result) {
    for (auto i = 0; i < data.size() / 2; i++) {
      result.push_back(cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1])));
    }
    return 0;
  }

  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    string value;
    if (params.find(",") != string::npos) {
      auto ps = xbrother::util::Split(",", params);
      int start_pos = std::stoi(ps[0]);
      int size = std::stoi(ps[1]);
      if (data.size() < (start_pos + size)) {
        Errorf("HB data size %d < (start %d + size %d)", data.size(), start_pos,
               size);
        return -1;
      }
      for (int i = start_pos; i < (start_pos + size); i++) {
        value +=
            Poco::NumberFormatter::formatHex(((((int8_t)data[i]) >> 4) & 0x0F));
        value += Poco::NumberFormatter::formatHex((((int8_t)data[i]) & 0x0F));
      }
    } else {
      //一位变两位
      std::for_each(data.begin(), data.end(), [&value](int8_t b) {
        value += Poco::NumberFormatter::formatHex(((b >> 4) & 0x0F));
        value += Poco::NumberFormatter::formatHex((b & 0x0F));
      });
    }
    res = value;
    return 0;
  }
};

class BHStrParser {
 public:
  static int encode(const param &data, const extParams &params,
                    result &result) {
    Errorf("BH encode, data:%s", data.c_str());
    std::for_each(data.begin(), data.end(), [&result](int8_t b) {
      Errorf("b: %X", b);
      result.push_back(Poco::NumberFormatter::formatHex(((b >> 4) & 0x0F))[0]);
      Errorf("%X", Poco::NumberFormatter::formatHex(((b >> 4) & 0x0F))[0]);
      result.push_back(Poco::NumberFormatter::formatHex((b & 0x0F))[0]);
      Errorf("%X", Poco::NumberFormatter::formatHex((b & 0x0F))[0]);
    });
    return 0;
  }

  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    Errorf("BH decode");
    string value;
    for (auto i = 0; i < data.size() / 2; i++) {
      value += cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
    }
    res = value;
    return 0;
  }
  static int HexStrToByte(const param &data, const extParams &params,
                          result &result) {
    int count = 0;
    for (int i = 0; i < data.size() / 2; i++) {
      result.push_back(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
      Errorf("buff[%d]=%d", count, (int)result[count]);
      count++;
    }
    return 0;
  }
};

class StringParser {
 public:
  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    string value;
    auto test = [&](char a) {
      string o;
      if (a >= 0 && a <= 9) {
        o = char(0x30 + a);
      } else if (a >= 0xA && a <= 0xF) {
        o = ('A' + (a - 0xA));
      }
      return o;
    };

    for (auto i = 0; i < data.size(); i++) {
      char l = data[i] & 0x0F;
      char h = (data[i] & 0xF0) >> 4;
      string o;
      o += test(h);
      o += test(l);
      value += o;
    }
    res = value;
    return 0;
  }
};

class AsciiStringParser {
 public:
  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    string value;
    for (auto i = 0; i < data.size(); i++) {
      if (data[i] == 0) {
        value += "00";
      } else {
        value += data[i];
      }
    }
    res = value;

    return 0;
  }
};

//暂时没有使用
template <typename T, typename F, typename E = EBigEndial<T, F>,
          typename D = DBigEndial<T, F>>
class hexBitField {
 public:
  static void encodeBitField(const param &data, const extParams &params,
                             result &result) {
    for (auto i = 0; i < data.size() / 2; i++) {
      result.push_back(cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1])));
    }
  }

  static int decodeBitField(const bytes &data, const extParams &params,
                            commResult &res) {
    poco_assert(data.size() % 2 == 0);
    bytes buf(sizeof(T));
    for (auto i = 0; i < sizeof(T); i++) {
      buf[i] = cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
    }
    D dcode;
    auto value = dcode(buf);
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

template <typename T, typename F, typename E = EBigEndial<T, F>,
          typename D = DBigEndial<T, F>>
class hexBit {
 public:
  static int decodeBit(const bytes &data, const extParams &params,
                       commResult &res) {
    try {
      D d;
      T value = d(data);
      int offset = stoi(params);
      res = GetCommBit(value, offset);
      return 0;
    } catch (...) {
      res = 0;
      return P_FUNC_PARAM_ERROR;
    }
  }
};

class CommHexBit {
 public:
  static int decodeBit(const bytes &data, const extParams &params,
                       commResult &res) {
    auto size = data.size() / 2;
    if (params.find("-") == string::npos) {
      poco_assert(data.size() % 2 == 0);
      bytes buf(size);
      for (auto i = 0; i < size; i++) {
        buf[i] = cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
      }
      switch (size) {
        case 1: {
          return hexBit<uint8_t, uint8_t>::decodeBit(buf, params, res);
        }
        case 2: {
          return hexBit<uint16_t, uint16_t>::decodeBit(buf, params, res);
        }
        case 4: {
          return hexBit<uint32_t, uint32_t>::decodeBit(buf, params, res);
        }
        case 8: {
          return hexBit<uint64_t, uint64_t>::decodeBit(buf, params, res);
        }
        default:
          return P_FUNC_DATA_LEN;
      }
    } else {
      switch (size) {
        case 1: {
          return hexBitField<uint8_t, uint8_t>::decodeBitField(data, params,
                                                               res);
        }
        case 2: {
          return hexBitField<uint16_t, uint16_t>::decodeBitField(data, params,
                                                                 res);
        }
        case 4: {
          return hexBitField<uint32_t, uint32_t>::decodeBitField(data, params,
                                                                 res);
        }
        case 8: {
          return hexBitField<uint64_t, uint64_t>::decodeBitField(data, params,
                                                                 res);
        }
        default:
          return P_FUNC_DATA_LEN;
      }
    }
  }
};

class KLFDMFloat64 {
 public:
  static int decode(const bytes &data, const extParams &params,
                    commResult &res) {
    auto size = data.size();
    if (size != 8) return P_FUNC_DATA_LEN;
    int A1 = TwoHexCharToChar(data[0], data[1]);
    int A2 = TwoHexCharToChar(data[2], data[3]);
    int A3 = TwoHexCharToChar(data[4], data[5]);
    int A4 = TwoHexCharToChar(data[6], data[7]);

    int valSign = ((A1 & 0x80) > 0) ? -1 : 1;
    int powSign = ((A1 & 0x40) > 0) ? -1 : 1;
    int powVal = (A1 & 0x3F) * powSign;
    auto b1Val = (pow(2, powVal) * valSign);
    res =
        (((((double)A4 / 256) + (double)A3) / 256) + (double)A2) / 256 * b1Val;
    return 0;
  }
};
}  // namespace parser
}  // namespace xbrother
#endif  // XBOARD2_HEX_PARSER_H
