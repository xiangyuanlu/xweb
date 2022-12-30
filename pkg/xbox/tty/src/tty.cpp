#include "common/tty.h"
#include "common/file.h"
#include "common/string.h"
#include "common/CJsonObject.h"

int Tty::GetTtysCount() {
    int count = 0;
    for (int i = 1; i < 100; i++) {
        string path = "/dev/ttyS" + to_string(i);
        if (!File::Exist(path)) {
            break;
        }
        count++;
    }
    return count;
}

bool Tty::GetTtysName(const string &com, string &ttys) {
    if (!String::StartWith(com, "com") || !String::StartWith(com, "COM")) {
        return false;
    }
    ttys = "/dev/ttys" + com.substr(3, com.size());
    return true;
}

void Tty::GenTtysToComMap(const string &path) {
    int count = GetTtysCount();
    CJsonObject obj;
    obj.Set("error_msg", "Succeed");
    obj.Set("error_code", "00");
    CJsonObject data_obj;
    for (int i = 1; i <= count; i++) {
        string ttyS = "/dev/ttyS" + to_string(i);
        string COM = "COM" + to_string(i);
        data_obj.Set(ttyS, COM);
    }
    obj.Set("data", data_obj);
    obj.SaveFile(path);
}