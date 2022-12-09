#pragma once
#include <string.h>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

using namespace std;
class Tty {
public:
    Tty(){}
    ~Tty(){}
    //获取ttys的个数，从ttyS1开始
    static int GetTtysCount();
    //生成tty和com的映射表
    static void GenTtysToComMap(const string &path);
    //获取ttySx -> comx
    static bool GetTtysName(const string &com, string &ttys);
};


