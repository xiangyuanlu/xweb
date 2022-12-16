#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <sys/stat.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <string.h>
#include "common/file.h"
#include "common/shell.h"
#include "common/log.h"

using namespace std;

//判断文件夹或者文件是否可以访问
bool File::Exist(const string &file_path) {
    return access(file_path.c_str(), F_OK) == 0;
}

int File::Size(const string &filepath) {
    ifstream in(filepath, ios::in | ios::binary);
    int l = in.tellg();
    in.seekg(0, ios::end);
    int m = in.tellg();
    in.close();
    return (m - l);
}

bool File::Write(const string &filepath, const string &content) {
    fstream out(filepath, ios::out | ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out.write(content.c_str(), content.size());
    out.close();
    return true;
}

bool File::Append(const string &filepath, const string &buf) {
    int fd = open(filepath.c_str(), O_WRONLY | O_APPEND | O_CREAT, S_IRUSR | S_IWUSR);
    if (fd < 0) {
        return false;
    }
    int r = write(fd, buf.c_str(), buf.size());
    if (r < 0) {
        close(fd);
        return false;
    }
    close(fd);
    return true;
}

bool File::Append(const string &filepath, const char* buf, int len) {
    int fd = open(filepath.c_str(), O_WRONLY | O_APPEND | O_CREAT, S_IRUSR | S_IWUSR);
    if (fd < 0) {
        return false;
    }
    int r = write(fd, buf, len);
    if (r < 0) {
        close(fd);
        return false;
    }
    close(fd);
    return true;
}

bool File::Delete(const string &file_path) {
    if (unlink(file_path.c_str()) != 0) {
        return false;
    }
    return true;
}

bool File::Rename(const string &src, const string &target) {
    if (rename(src.c_str(), target.c_str()) != 0) {
        return false;
    }
    return true;
}

bool File::Read(const string &filepath, string &content) {
    if (!Exist(filepath)) {
        return false;
    }
    ifstream ifile((const char *) filepath.c_str());
    ostringstream buf;
    char ch;
    while (buf && ifile.get(ch)) {
        buf.put(ch);
    }
    content = buf.str();
    return true;
}

void File::Fsync(const string &file_path) {
    int fd = open(file_path.c_str(), O_WRONLY | O_APPEND | O_CREAT, S_IRUSR | S_IWUSR);
    fsync(fd);
    close(fd);
}

void File::Merge(const string &path, const string &filename, int max_count) {
    std::vector<string> vctFilePath;
    string dest_file_path = path + filename;
    string cmd = "";
    for (int i = 0; i < max_count; i++) {
        string file_path = path + filename + "-" + to_string(i);
        if (File::Exist(file_path)) {
            cmd += file_path + " ";
        }
    }

    if (cmd.size() > 0) {
        cmd = "cat " + cmd + " > " + dest_file_path;
        Errorf("MergeFile cmd:%s", cmd.c_str());
        Shell::ExecCmdWithoutResult(cmd);
        string file_path = path + filename + "-*";
        Shell::ExecCmdWithoutResult("rm -rf " + file_path);
    }
}

bool File::IsUsed(const string &file_path) {
    if (!Exist(file_path)) {
        return false;
    }
    string cmd = "fuser " + file_path;
    string result;
    Shell::ExecCmdWithResultNoEndl(cmd, result);
    if (result.size() > 0) {
        return true;
    }
    return false;
}

/*------------------------------------director-------------------------------------------*/
bool Dir::Exist(const string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool Dir::Create(const string &name) {
    if (Exist(name)) {
        return true;
    }
    if (mkdir(name.c_str(), 0755) != 0) {
        return false;
    }
    return true;
}

bool Dir::Delete(const string &dir) {
    if (rmdir(dir.c_str()) != 0) {
        return false;
    }
    return true;
}

void Dir::ScanDir(const string &directory, vector<string> &files) {
    if (directory.size() == 0) {
        return;
    }

    struct stat s;
    lstat(directory.c_str(), &s);
    if (!S_ISDIR(s.st_mode)) {
        return;
    }

    struct dirent *filename;
    DIR *dir;
    dir = opendir(directory.c_str());
    if (NULL == dir) {
        return;
    }

    while ((filename = readdir(dir)) != NULL) {
        if (strcmp(filename->d_name, ".") == 0 || strcmp(filename->d_name, "..") == 0) {
            continue;
        }
        char wholePath[256] = {0};
        sprintf(wholePath, "%s/%s", directory.c_str(), filename->d_name);
        string strFile = wholePath;
        files.push_back(strFile);
    }
}

string format(const char *fmt, ...) {
    char buffer[500];
    unique_ptr<char[]> release1;
    char *base;
    for (int iter = 0; iter < 2; iter++) {
        int bufsize;
        if (iter == 0) {
            bufsize = sizeof(buffer);
            base = buffer;
        } else {
            bufsize = 30000;
            base = new char[bufsize];
            release1.reset(base);
        }
        char *p = base;
        char *limit = base + bufsize;
        if (p < limit) {
            va_list ap;
            va_start(ap, fmt);
            p += vsnprintf(p, limit - p, fmt, ap);
            va_end(ap);
        }
        // Truncate to available space if necessary
        if (p >= limit) {
            if (iter == 0) {
                continue;       // Try again with larger buffer
            } else {
                p = limit - 1;
                *p = '\0';
            }
        }
        break;
    }
    return base;
}

