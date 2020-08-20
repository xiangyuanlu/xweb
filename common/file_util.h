#ifndef FILE_UTIL_H
#define FILE_UTIL_H
#include "typedef.h"

//判断文件夹或者文件是否可以访问
bool CanAccess(const string &dir);
//创建文件夹，支持递归路径，若存在则返回true
bool mkdir(const string &dirPath);
//获取文件大小
int GetFileSize(const string &filepath);
//读取文件内容
bool ReadFile(const string &filepath, string &buf);
//写入文件
bool WriteFile(const string &filepath, const string &content);

void RemoveFile(const string &filepath);
//列出一个目录下的所有文件
void ScanDir(const char* dirname,vector<string>& files);

#endif