#pragma once
#include "parse.h"

namespace  xbrother
{
class snmpParse
{
public:
    snmpParse(xlsxParse *ptr) : parse_(ptr) {}
    //具体的解析方法
    std::shared_ptr<templateManage> parse();

private:
    //验证格式
    bool validateFormat();
    xlsxParse *parse_;
};

} // namespace xboard