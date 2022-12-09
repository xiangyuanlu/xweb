#pragma once
#include <memory>
#include <string>
#include <vector>
#include "templateManage.h"
using namespace std;
namespace xbrother{
    class loadManage{
    public:
        static bool setTemplateDir(const string &templateDir,int ttlSec);
        static shared_ptr<templateManage> load(const string &templateType) noexcept;
        static shared_ptr<templateManage> loadFile(const string &path) noexcept;

        static bool getBaseInfoByBoardType(const string &deviceType,baseInfo &info) noexcept ;
        static bool getBaseInfoByName(const string &name ,baseInfo &info) noexcept;
        static bool getBaseInfoByPath(const string &path,baseInfo &info) noexcept;

        static shared_ptr<templateManage> loadByName(const string &filename) noexcept;
        static bool listTemplates(std::vector<string> &tpls);
        static bool removeTemplate(const string &deviceType);

    private:
        static string templateDir_;
        static int ttlSec_;
    };

} // namespace xboard
