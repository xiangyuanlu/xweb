#include "parser.h"
#include "parser_func_manage.h"

#include "lib/types/error_code.h"

using namespace std;
namespace xbrother {
    namespace parser {
        bool Encode(const string &name, const param &data, const extParams &params, result &buf) {
            auto encode = parserManage::getParserManage().getEcode(name);
            if (encode) {
                if (encode(data, params, buf) != 0) {
                    return false;
                }
                return true;
            }
            return false;
        }

        //T 类型：int64_t, float, string
        template <>
        //data 为要处理的数据，param为扩展的参数主要是对编码的参数和方式作进一步的说明和解释
        int Decode<int64_t>(const string &name, const bytes &data, const extParams &params, int64_t &t) {
            auto decode = parserManage::getParserManage().getDecode(name);
            if (decode) {
                commResult res;
                auto ret = decode(data, params, res);
                if (ret != 0) {
                    return ret;
                }
                res.convert(t);
                return SUCCESS_X;
            }
            return P_FUNC_NOT_EXIST;
        }

        template <>
        //data 为要处理的数据，param为扩展的参数主要是对编码的参数和方式作进一步的说明和解释
        int Decode<double>(const string &name, const bytes &data, const extParams &params, double &t) {
            auto decode = parserManage::getParserManage().getDecode(name);
            if (decode) {
                commResult res;
                auto ret = decode(data, params, res);
                if (ret != 0) {
                    return ret;
                }
                res.convert(t);
                return SUCCESS_X;
            }
            return P_FUNC_NOT_EXIST;
        }

        template <>
        //data 为要处理的数据，param为扩展的参数主要是对编码的参数和方式作进一步的说明和解释
        int Decode<string>(const string &name, const bytes &data, const extParams &params, string &t) {
            auto decode = parserManage::getParserManage().getDecode(name);
            if (decode) {
                commResult res;
                auto ret = decode(data, params, res);
                if (ret != 0) {
                    return ret;
                }
                res.convert(t);
                return SUCCESS_X;
            }
            return P_FUNC_NOT_EXIST;
        }
    }
}