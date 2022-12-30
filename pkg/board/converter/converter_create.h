#ifndef XBOARD2_CONVERTER_CREATE_H
#define XBOARD2_CONVERTER_CREATE_H

#include <string>
#include <vector>
#include <memory>
#include "parse_lua.h"
#include "eluna/eluna/ELuna.h"
#include "template/templateManage.h"
#include "parse_param.h"
#include "parse_arifmetic.h"
#include "arifmetic.h"
#include "lib/types/publisher.h"
#include "common/log.h"
#include "lib/util/strings.h"
#include <mutex>

using namespace std;
namespace xbrother
{
    namespace convert
    {

        class converter
        {
        public:
            static shared_ptr<converter> create(string &strCode, shared_ptr<xbrother::templateManage> templateData);

            //给表达式绑定参数值
            void bindParamValue(list<shared_ptr<xbrother::publisher::ISpotInfo>> &infos);

            //表达式的计算方法调用
            template <typename T>
            bool exec(T &value) noexcept
            {
                try
                {
                    Debugf("******enter exec**********");
                    Debugf("******parse_type:**********");
                    if (type_ == LUA)
                    {
                        if (funcName_ == "")
                        {

                            funcName_ = luaParse::loadLuaCode(code_, params_);
                            //Errorf("wrong lua func");
                            //return false;
                        }
                        // std::unique_lock<std::mutex> lck(lock_lua);
                        ELuna::LuaSingaFunction<T> luaFunc(luaParse::getState(), funcName_.c_str());
                        for (auto &value : params_)
                        {
                            switch (value.type)
                            {
                            case converValue::INT:
                            {
                                if (value.spotInfo_)
                                {
                                    Debugf("value:%s", value.spotInfo_->GetValue().c_str());
                                    auto pValue = std::stoi(value.spotInfo_->GetValue());
                                    luaFunc.pushArg(pValue);
                                }
                                else
                                {
                                    luaFunc.pushArg(0); //TODO用0作为默认值
                                }
                                break;
                            }
                            case converValue::FLOAT:
                            {
                                if (value.spotInfo_)
                                {
                                    auto pValue = xbrother::util::Stoi<double>(value.spotInfo_->GetValue());
                                    luaFunc.pushArg(pValue);
                                }
                                else
                                {
                                    luaFunc.pushArg(0); //TODO
                                }
                                break;
                            }
                            case converValue::STRING:
                            {
                                if (value.spotInfo_)
                                {
                                    luaFunc.pushArg(value.spotInfo_->GetValue());
                                }
                                else
                                {
                                    luaFunc.pushArg(""); //TODO
                                }
                                break;
                            }
                            }
                        }
                        value = luaFunc();
                        Debugf("*******enter lua and return true*********");
                        return true;
                    }
                    string code = code_;
                    for (auto &value : params_)
                    {
                        if (value.spotInfo_)
                        {
                            paramParse::replate(code, value.paramName, value.spotInfo_->GetConvertValue());
                        }
                        else
                        {
                            Errorf("%s value.spotInfo_ is null", __FUNCTION__);
                            paramParse::replate(code, value.paramName, "0"); //TODO
                        }
                    }
                    string::size_type it = code.find('/');
                    if (it != string::npos && code[it + 1] == '0')
                    {
                        Debugf("****************");
                        return false;
                    }
                    Arifmetic ari(code.c_str());
                    if (ari.CheckforCorrect() && ari.WorkwithStack())
                    {
                        value = ari.Result();
                        //Errorf("%s check no error, value: %lf", __FUNCTION__, value);
                        return true;
                    }
                    value = T{};
                    return false;
                }
                catch (const std::exception &e)
                {
                    value = T{};
                    Errorf("convert error : %s", e.what());
                    return false;
                }

                // catch (...)
                // {

                //     Errorf("*******error occured*********");
                //     return false;
                // }
            }

        private:
            std::vector<converValue> params_; //表达式所有的参数
            enum converterType
            {
                LUA = 0,      //lua脚本
                ARIFMETIC = 1 //4则运算
            };
            converterType type_; //表达式类型
            string funcName_;    //方法名
            string code_;        //表达式列表

            std::mutex lock_lua;
        };
    }
}
#endif //XBOARD2_CONVERTER_CREATE_H
