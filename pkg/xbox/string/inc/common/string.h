#pragma once
#include <string.h>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

using namespace std;

class String {
public:
    /*------------------------------字符串与容器---------------------------------*/
    //根据patten将str切割并去除patten，返回切割后的数组, n: 分隔次数
    static vector<string> Split(const string &str, const string &pattern, int n = -1);
    static vector<string> SplitByIndex(const string &str, const string &pattern, int index = 1);
    //使用;进行切割，再根据子段中的=或;进行提取map
    static bool ToMap(const string &src, map<string, string> &mapResult);
    static string VectorToString(const std::vector<string> vctString, const string sPattern = ",");

    /*------------------------------string和char*的转化-----------------------------*/
    static string FromCharArray(unsigned char* c, int len);

    /*------------------------------字符串分隔---------------------------------*/
    //删除str中的所有delStr字符串
    static string Strip(const string &str, const string &delStr);
    //若str头部包含delStr，则删除
    static string StripLeft(const string &str, const string &delStr);
    //若str尾部包含delStr，则删除
    static string StripRight(const string &str, const string &delStr);
    //将原字符串srcStr中的srcPattern，替换为destPatten
    static string Replace(const string &srcStr, const string &srcPattern, const string &destPatten);

    /*-------------------------------字符串和数字转化------------------------------*/
    //将十六进制的数字字符串转化为数值型变量
    static int HexStringToInt(const string &srcStr);
    //将十进制的数字字符串转化为数值型变量
    static int DecStringToInt(const string &srcStr);
    //将string转化成十六进制char数组
    static void StringToHexIntArray(const string &inputHexStrr, char *output);
    //将s中的内容转成16进制字符串形式
    static string ToHexString(unsigned char *s, int n, bool addSpace = false);
    static void ToHexCharArray(unsigned char *s, int n, char *output, bool addSpace = false);
    //int数据转hex string，255->FF
    static string IntToHexString(unsigned int d);
    static float ToFloat(string &data);

    static int BigDataCompare(const string& leftStr, const string& rightStr, const string& delimiter = " ");

    /*---------------------------------大小写转化------------------------------------------*/
    //将str转化为小写
    static string ToLower(const string &str);
    //将str转化为大写
    static string ToUpper(const string &str);

    /*----------------------------------字符串比较-----------------------------------------*/
    static bool StartWith(const string &src, const string &header);
    static bool EndWith(const string &src, const string &tail);
    static bool Contain(const string &src, const string &patten);
    static bool is_pre_gt_post(const string &pre_id, const string &post_id);

    /*------------------------------------------------------------------------------*/
    //浮点数的小数位控制
    static float FloatRound(float data, int dotSize);
    static float FloatLimit(float data, int dotSize);
    // 1.0 -> 3f800000
    static void FloatToHex(float HEX, string &str);
    //3f800000  -> 1.0
    static float HexStringToFloat(string &sData);

    static std::vector<int> IpToVctInt(const string &ip);
};


