#if 0
#include "typedef.h"
#include "json_util.h"
#include "string_util.h"
#include "file_util.h"
#include "json/CJsonObject.h"
using namespace std;
using namespace neb;
int main(int argc, char** argv) {
    string content;
    GetFileSize("timezone3.json");
    ReadFile("timezone3.json", content);
    cout<<"content:"<<endl;
    cout<<content<<endl;
    CJsonObject obj(content);
    string path;
    if (!obj["timezone"].Get("1", path)) {
        cout<<"fail"<<endl;
    } else {
        cout<<"ok:"<<path<<endl;
    }

}
#endif