//
// Created by chenjiachuan on 2019/6/26.
//
#include "converter_create.h"
#include "parse_arifmetic.h"
#include "common/log.h"
#include <cstring>

using namespace std;
using namespace xbrother;
using namespace xbrother::publisher;
namespace xbrother
{
    namespace convert
    {
        void converter::bindParamValue(list<shared_ptr<ISpotInfo>> &infos)
        {
            for (auto &param : params_)
            {
                Debugf("bindParamValue paramName:%s", param.paramName.c_str());
                param.spotInfo_ = paramParse::getParamValue(param.paramName, infos);
                if (!param.spotInfo_)
                {
                    Errorf("bind param vlaue spot is null paramName:%s strCode:%s",
                           param.paramName.c_str(), code_.c_str());
                }
            }
        }

        shared_ptr<converter> converter::create(string &strCode, shared_ptr<templateManage> templateData)
        {
            auto conver = make_shared<converter>();
            //是lua脚本
            if (strCode.find("lua:") != string::npos)
            {
                strCode.replace(strCode.find("lua:"), strlen("lua:"), "");
                conver->type_ = LUA;
                conver->code_ = strCode;
                luaParse::parse(strCode, conver->params_, conver->funcName_, templateData);
            }
            else
            {
                conver->type_ = ARIFMETIC;
                conver->code_ = strCode;
                arifmeticParse::parse(strCode, conver->params_, templateData);
            }
            Debugf("convverter create strCode:%s", strCode.c_str());
            return conver;
        }
    }
}
