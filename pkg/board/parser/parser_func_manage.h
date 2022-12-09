#ifndef XBOARD2_PARSERMANAGE_H
#define XBOARD2_PARSERMANAGE_H

#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <functional>
#include "parser.h"
#include "Poco/Exception.h"
#include "Poco/Dynamic/Var.h"
#include "Poco/Bugcheck.h"
#include "Poco/Dynamic/Struct.h"
#include "Poco/Dynamic/Pair.h"
using namespace std;
namespace xbrother {
    namespace parser {
        typedef Poco::Dynamic::Var commResult;
        typedef std::function<int(const param &data, const extParams &params, result &resBuf)> ecodeFunc;
        typedef std::function<int(const bytes &data, const extParams &params, commResult &res)> decodeFunc;

//解析管理方法
        class parserManage {
        public:
            static parserManage &getParserManage() {
                static parserManage manage;
                return manage;
            }

            void initMappingDecodeFunc();

            void initMappingEncodeFunc();

            string GetParserVersion();

            ecodeFunc getEcode(const string &name);

            decodeFunc getDecode(const string &name);

        private:
            mutex lock_;
            //编码mapp
            unordered_map<string, ecodeFunc> encodes;
            //解码mapp
            unordered_map<string, decodeFunc> decodes;
        };
    }
}
#endif //XBOARD2_PARSERMANAGE_H
