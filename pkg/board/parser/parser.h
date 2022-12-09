#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <functional>
#include "parser_helper.h"

namespace xbrother {
    namespace parser {
        typedef std::vector<unsigned char> result;
        typedef string param;
        typedef string extParams;

        //data 为要处理的数据，param为扩展的参数主要是对编码的参数和方式作进一步的说明和解释
        bool Encode(const string &name, const param &data, const extParams &params, result &buf);

        //T 类型：int64_t, float, string
        template <typename T>
        //data 为要处理的数据，param为扩展的参数主要是对编码的参数和方式作进一步的说明和解释
        int Decode(const string &name, const bytes &data, const extParams &params, T &t);

    } // namespace parser
} // namespace xbrother
