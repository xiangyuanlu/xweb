#ifndef XBOARD_BYTEEXTPARSE_H
#define XBOARD_BYTEEXTPARSE_H
#include "parse.h"
namespace xbrother {
    class byteExtParse {
    public:
        byteExtParse(xlsxParse *ptr) : parse_(ptr) {}
        //具体的解析方法
        std::shared_ptr<templateManage> parse();

    private:
        //验证格式
        bool validateFormat();
        xlsxParse *parse_;
    };

} // namespace xboard
#endif //XBOARD_BYTEEXTPARSE_H
