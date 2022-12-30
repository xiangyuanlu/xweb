//
// Created by chenjiachuan on 2019/6/21.
//
#ifndef XBOARD2_PARSE_LUA_H
#define XBOARD2_PARSE_LUA_H

#include <string>
#include <vector>
#include "eluna/eluna/ELuna.h"
#include <mutex>
#include "parse_param.h"
#include "template/templateManage.h"

using namespace std;

namespace xbrother
{
    namespace convert
    {
        class luaParse
        {
        public:
            //解析
            static void parse(const string &strCode, std::vector<converValue> &values, string &funcName,
                              shared_ptr<xbrother::templateManage> templateData);

            //清理lua的运行环境
            static void clearLuaState();

            static lua_State *getState()
            {
                if (luaParse::state_ == nullptr)
                {
                    luaParse::state_ = ELuna::openLua();
                }
                return state_;
            };
            static string loadLuaCode(const string &strCode, std::vector<converValue> &values);

        private:
            //生成方lua的方法名

            //生成全局的就字符串
            static string getGloabeName();

            static __thread lua_State *state_;
            //初使lua_state
            static std::once_flag initState_;
            //清理lua_state
            static std::once_flag clearState_;
        };
    }
}

#endif //XBOARD2_PARSE_LUA_H
