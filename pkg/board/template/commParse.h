#ifndef XBOARD_COMMPARSE_H
#define XBOARD_COMMPARSE_H
#include "parse.h"

namespace xbrother {
    class commParse {
    public:
        commParse(xlsxParse *ptr) : parse_(ptr) {}
        //具体的解析方法
        std::shared_ptr<templateManage> parse();

    private:
        //验证格式
        bool validateFormat();
        xlsxParse *parse_;
    };
} // namespace xboard
#endif //XBOARD_COMMPARSE_H
