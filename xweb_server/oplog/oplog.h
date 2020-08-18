#ifndef XWEB_OPLOG_H
#define XWEB_OPLOG_H

#include "common/typedef.h"

typedef struct OpLogUnit {
    int id;
    string user;
    string module;
    string type;
    string time;
    string ip;
    string desc;
    string result;
    string args;
} S_OpLog;

typedef struct OpLogResult {
    vector<int> id;
    vector<string> user;
    vector<string> time;
    vector<string> module;
    vector<string> type;
    vector<string> ip;
    vector<string> desc;
    vector<string> result;
    vector<string> args;
} S_OpLogResult;

class OpLog {
public:
    OpLog(const OpLog &) = delete;
    OpLog &operator=(const OpLog &) = delete;

    static OpLog* Instance();
    E_ERROR Init(const string &dbFile);

    void writeOpLog(S_OpLog &op);
    void writeOpLog(const string &user = "", const string &module = "", const string &type = "", const string &ip = "", const string &desc = "", const string &result = "成功", const string &args = "");

    E_ERROR getOpLog(S_OpLogResult &result, const string &user, const string &timeGt, const string &timeLt, const string &desc, int pageStart, int pageSize, int &resultCount);

private:
    OpLog();
    ~OpLog();
    string m_dbFile;
    static OpLog *m_pInstance;
    class CGarbo { //自动析构示例
    public:
        ~CGarbo() {
            if (OpLog::m_pInstance != nullptr) {
                delete OpLog::m_pInstance;
                OpLog::m_pInstance = nullptr;
            }
        }
    };
    static CGarbo gc;
};

#endif
