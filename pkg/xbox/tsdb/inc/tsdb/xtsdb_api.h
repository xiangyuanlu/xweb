//
// Created by wuzhixi on 2020/5/11.
//
#pragma once
#include "xtsdb_define.h"

/*------------------------------------------------API-----------------------------------------------------*/
E_ERROR_XTSDB XtsdbInit(string confFile);//初始化xtsdb, cofPath:配置参数文件存储路径
E_ERROR_XTSDB XtsdbSetConfig(const TConfigParam &param);//更新配置
E_ERROR_XTSDB XtsdbGetConfig(TConfigParam &param);//获取配置
E_ERROR_XTSDB XtsdbAddData(const list<TDataUnit> &dataList, list<int> &errList); //添加数据
E_ERROR_XTSDB XtsdbGetData(const TWebParam &param, vector<TDataUnit> &dataVct);//获取数据
