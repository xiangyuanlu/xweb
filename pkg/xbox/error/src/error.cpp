#include <common/error.h>

map<EError, string> ErrorString = {
        {ErrorNone, "Succeed"},
        {ErrorParamError, "Param error"},

        {ErrorOpenFail, "Open fail"},
        {ErrorReadFail, "Read fail"},
        {ErrorWriteFail, "Write fail"},
        {ErrorFileNotExist, "File not exist"},
        {ErrorFileCheckFailed, "File check fail"},

        {ErrorDbWriteFail, "Db write fail"},
        {ErrorDbReadFail, "Db read fail"},
        {ErrorDbDeleteFail, "Db delete fail"},

        {ErrorAuthFail, "Login fail, username or password error"},
        {ErrorAuthUnauthorized, "Auth unauthorized"},
        {ErrorChangePasswordFail, "修改密码失败"},

        {ErrorConnectTimeout, "Connect Timeout"},
        {ErrorConnectFail, "Connect Fail"},

        {ErrorNtpUpdateFail, "Ntp update fail"},
        {ErrorNotExist, "not exist"},
        {ErrorTimeLimit, "time limit"},
        {ErrorTimeout, "AutoAddressing timeout"},
        {ErrorUnknown, "Unknown"},
};

string GetErrorString(EError eError) {
    if (ErrorString.find(eError) != ErrorString.end()) {
        return ErrorString[eError];
    }
    return "Unknown";
}