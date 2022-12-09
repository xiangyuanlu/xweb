#pragma once
#include <map>
#include <string>
#include <iostream>

#include "macro.h"
#include "common/log.h"
using namespace std;

typedef std::map<string, string> StrStrMap;
typedef StrStrMap::value_type StrStrMapValue;

/**
 * @description: 把字符参数分隔成map
 * @param ：传入的字符串，格式为aaa=bb;ccc=dd
 * @return: StrStrMap类型，
 */
StrStrMap SplitParams(const char* params);

/**
 * @description: 根据string分隔成std::pair
 * @param {str}: 字符中格式：aaa=bb 
 * @return: ("aaa", "bb"),如果格式不对，则返回("","")
 */
StrStrMapValue SplitString(const string &str);

