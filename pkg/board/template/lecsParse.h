#pragma once
#include "parse.h"

using namespace std;
namespace xbrother {
    class lecsParse {
    public:
        lecsParse(xlsxParse *ptr) : parse_(ptr) {}

        //具体的解析方法
        shared_ptr<templateManage> parse();

    private:
        //验证格式
        bool validateFormat();

        xlsxParse *parse_;
    };

} // namespace xboard