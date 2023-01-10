#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <memory>
#include <iostream>
#include "common/optional.h"

using namespace std;

Optional<string> get_result() {
    string ret("abc");
    return ret;
}

bool get_result(string &ret) {
    ret = "asbc";
    return true;
}

int main(int argc, char **argv) {
    Optional<string> a("ok");
    cout<<"a:"<<*a<<endl;
    Optional<string> ret = get_result();
    if (ret) {
        cout<<"ret:"<<*ret<<endl;
    }

    string res;
    bool ret = get_result(res);
    if (ret) {
        cout<<res<<endl;
    }
    return 0;
}