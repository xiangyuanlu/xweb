//
// Created by chenjiachuan on 2019/6/24.
//

#include "parse_lua.h"
#include "common/log.h"
#include "parse_param.h"
#include <memory>
#include "parse_param.h"
#include "Poco/NumericString.h"

using namespace std;
using namespace Poco;
using namespace xbrother;
using namespace ELuna;

namespace xbrother
{
    namespace convert
    {
        __thread lua_State *luaParse::state_ = nullptr;
        std::once_flag luaParse::initState_;
        std::once_flag luaParse::clearState_;

        void luaParse::parse(const string &strCode, vector<converValue> &values, string &funcName,
                             shared_ptr<xbrother::templateManage> templateData)
        {
            //step 1初使用lua环境
            // std::call_once(initState_, []
            //                {
            //                    luaParse::state_ = ELuna::openLua();
            //                    Infof("lua parse init lua state sucess");
            //                });
            if (luaParse::state_ == nullptr)
            {
                luaParse::state_ = ELuna::openLua();
            }
            //step 2解析
            paramParse::parse(values, strCode, templateData);
            //funcName = loadLuaCode(strCode, values);
        }

        //清理lua的运行环境
        void luaParse::clearLuaState()
        {
            call_once(clearState_, []
                      {
                          if (luaParse::state_ != nullptr)
                          {
                              closeLua(luaParse::state_);
                              Infof("lua parse clear lua state sucess");
                          }
                      });
        }

        //加载代码字符串进lua解析器
        string luaParse::loadLuaCode(const string &strCode, vector<converValue> &values)
        {
            string funcName = getGloabeName();
            string paramStr = "";
            for (auto &val : values)
            {
                paramStr += val.paramName + ",";
            }
            paramStr = paramStr.substr(0, paramStr.size() - 1);
            string soureSrc = "function " + funcName + "(" + paramStr + ") ";
            soureSrc += strCode;
            soureSrc += " end";
            Debugf("lua parse crate func context:%s", soureSrc.c_str());
            if (luaParse::state_ == nullptr)
            {
                luaParse::state_ = ELuna::openLua();
            }
            if (!loadLuaString(state_, soureSrc.c_str()))
            {
                return "";
                Errorf("load lua string sucess code:%s", soureSrc.c_str());
            }
            return funcName;
        }

        //生成全局的方法名字符串
        string luaParse::getGloabeName()
        {
            static int index = 0;
            string strIndex;
            Poco::intToStr(index++, 10, strIndex);
            return "luaCommFunc" + strIndex;
        }

    }
}
