#ifndef XBOARD2_SANTAK_H
#define XBOARD2_SANTAK_H

#include <string>
#include <vector>

#include "Poco/Bugcheck.h"
#include "Poco/Format.h"
#include "Poco/NumberFormatter.h"
#include "Poco/String.h"
#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/util/strings.h"
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"

namespace xbrother {
namespace parser {
class santakParser {
 public:
  static int EHexString(const param &data, const extParams &params,
                        result &result) {
    try {
      auto ps = xbrother::util::Split(",", params);
      int nlen = std::stoi(ps[0]);
      int retLen = std::stoi(ps[1]);
      for (auto i = 0; i < data.size() / 2; i++) {
        result[i] = cbyte(TwoHexCharToChar(data[2 * i], data[2 * i + 1]));
      }
      int paddSize = (result.size() < nlen) ? nlen - result.size() : 0;
      for (int i = 0; i < paddSize; i++) {
        result.push_back(0);
      }
      return 0;
    } catch (...) {
      Errorf("EHexString fail param:%s", data.c_str(), " extParm:%s",
             params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
  }

  static int DHexString(const bytes &data, const extParams &params,
                        commResult &result) {
    try {
      auto ps = xbrother::util::Split(",", params);
      // nlen长度是截取的长度，解码数据长度不能超过此长度
      int nlen = std::stoi(ps[0]);
      int retLen = std::stoi(ps[1]);
      poco_assert(data.size() >= nlen);
      string value;
      std::for_each(data.begin(), data.begin() + nlen,
                    [&value](unsigned char d) {
                      value += Poco::NumberFormatter::formatHex(d);
                    });
      if (data.size() >= retLen) {
        result = value.substr(0, retLen);
      } else {
        for (int i = 0; i < retLen - data.size(); i++) {
          value += "0";
        }
      }
      result = value;
      return 0;
    } catch (...) {
      Errorf("DHexString fail extParma:%s", params.c_str());
      result = "";
      return P_FUNC_PARAM_ERROR;
    }
  }

  static int ESantakStr(const param &data, const extParams &params,
                        result &result) {
    auto ps = xbrother::util::Split(",", params);
    try {
      int nlen = std::stoi(ps[0]);
      string fmt = ps[1];
      string rep_str = ps[2];
      string value = Poco::format(fmt, data);
      value = Poco::replace(value, string(" "), rep_str);
      std::for_each(value.begin(), value.end(),
                    [&result](int value) { result.push_back(value); });
      return 0;
    } catch (...) {
      Errorf("ESantakStr fail param:%s", data.c_str(), " extParams:%s",
             params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
  }

  static int DSantakStr(const bytes &data, const extParams &params,
                        commResult &result) {
    auto ps = xbrother::util::Split(",", params);
    try {
      int start = std::stoi(ps[0]);
      int end = std::stoi(ps[1]);
      string rep_str = ps[2];
      --start;
      if (start < 0) {
        start = 0;
      }
      string value;
      for (int i = start; i < end; i++) {
        value += data[i];
      }
      value = Poco::replace(value, string(" "), rep_str);
      result = value;
      return 0;
    } catch (...) {
      Errorf("DSantakStr fail extParams:%s", params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
  }

  static int EIntStr(const param &data, const extParams &params,
                     result &result) {
    auto ps = xbrother::util::Split(",", params);
    try {
      int nlen = std::stoi(ps[0]);
      string fmt = ps[1];
      string value = Poco::format(fmt, data);
      std::for_each(value.begin(), value.end(),
                    [&result](char value) { result.push_back(value); });
      return 0;
    } catch (...) {
      Errorf("EIntStr fail param:%s", data.c_str(), " extParams:%s",
             params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
  }

  static int DIntStr(const bytes &data, const extParams &params,
                     commResult &result) {
    int value;
    string strValue;
    std::for_each(data.begin(), data.end(),
                  [&strValue](char value) { strValue += value; });
    Poco::NumberParser::tryParse(strValue, value);
    result = value;
    return 0;
  }

  static int DFloatStr(const bytes &data, const extParams &params,
                       commResult &result) {
    double value;
    string strValue;
    std::for_each(data.begin(), data.end(),
                  [&strValue](char value) { strValue += value; });
    Poco::NumberParser::tryParseFloat(strValue, value);
    result = value;
    return 0;
  }

  static int DFloatSubStr(const bytes &data, const extParams &params,
                          commResult &result) {
    auto ps = xbrother::util::Split(",", params);
    if (ps.size() != 2) {
      Debugf("DFloatSubStr param is valdate fail %s", params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
    try {
      int start = std::stoi(ps[0]);
      int end = std::stoi(ps[1]);
      --start;
      if (start < 0) {
        start = 0;
      }
      string strValue;
      for (int i = start; i < end; i++) {
        strValue += data[i];
      }
      double value;
      Poco::NumberParser::tryParseFloat(strValue, value);
      result = value;
      return 0;
    } catch (...) {
      Debugf("DFloatSubStr fail  extParams:%s", params.c_str());
    }
    return P_FUNC_PARAM_ERROR;
  }

  //暂不实现
  static int EFloatStr(const param &data, const extParams &params,
                       commResult &result) {
    return 0;
  }

  //不用实现
  static int DConstSpace(const bytes &data, const extParams &params,
                         commResult &result) {
    return 0;
  }

  //不用实现
  static int EConstSpace(const param &data, const extParams &params,
                         commResult &result) {
    return 0;
  }

  //同DIntStr实现一致
  template <typename T>
  static int DBytesOneInt(const bytes &data, const extParams &params,
                          commResult &result) {
    try {
      if (params.find(",") != string::npos) {
        auto ps = xbrother::util::Split(",", params);
        int start = std::stoi(ps[0]) - 1;
        int end = std::stoi(ps[1]) - 1;
        if (start < 0 || end > data.size()) {
          result = 0;
          return P_FUNC_PARAM_ERROR;
        }
        T value = {};
        int b = 0;
        for (int i = start; i <= end; i++) {
          b = end - i;
          if (data[i] == '1') {
            SetCommBit(value, b, true);
          } else {
            SetCommBit(value, b, false);
          }
        }
        result = value;
      } else {
        auto index = std::stoi(params) - 1;
        if (data[index] == '1') {
          result = 1;
        } else {
          result = 0;
        }
      }
      return 0;
    } catch (...) {
      result = 0;
      Errorf("EIntStr fail  extParams:%s", params.c_str());
      return P_FUNC_PARAM_ERROR;
    }
  }

  //同EIntStr实现一致
  static int EBytesOneInt(const param &data, const extParams &params,
                          result &result) {
    return EIntStr(data, params, result);
  }
};
}  // namespace parser
}  // namespace xbrother
#endif  // XBOARD2_SANTAK_H
