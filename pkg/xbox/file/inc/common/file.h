#pragma once
#include <stdarg.h>

#include <string>
#include <vector>
using namespace std;
/*---------------------------------File-------------------------------------*/
class File {
 public:
  static bool CheckNullOrEmpty(const string &file_path);
  static bool Exist(const string &file_path);
  static bool Delete(const string &file_path);
  static bool Rename(const string &src, const string &target);
  static bool Write(const string &file_path, const string &content);
  static bool Append(const string &filepath, const string &buf);
  static bool Append(const string &filepath, const char *buf, int len);
  static bool Read(const string &file_path, string &buf);
  static int Size(const string &file_path);
  static bool IsUsed(const string &file_path);
  static void Fsync(const string &file_path);
  //合并文件：cat filename-0 filename-1 .... > filename
  static void Merge(const string &path, const string &filename,
                    int max_count = 20);
  // maxcount 10 to 20 ，支持40M以内的安装包合并
};

/*---------------------------------directory-------------------------------------*/
class Dir {
 public:
  static bool Exist(const string &dir);
  static bool Delete(const string &dir);
  static bool Create(const string &dir);
  //获取一个目录下的所有文件
  static void ScanDir(const string &dir, vector<string> &files);
};

string format(const char *fmt, ...);