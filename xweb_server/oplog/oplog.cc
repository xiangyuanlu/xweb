#include <iostream>

#include "Poco/Data/Date.h"
#include "Poco/Data/Time.h"
#include "Poco/Data/LOB.h"
#include "Poco/Data/Statement.h"
#include "Poco/Data/RecordSet.h"
#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SessionFactory.h"
#include "Poco/Data/SQLite/Connector.h"
#include "Poco/Data/SQLite/Utility.h"
#include "Poco/Data/SQLite/Notifier.h"
#include "Poco/Data/SQLite/Connector.h"
#include "Poco/Dynamic/Var.h"
#include "Poco/Data/TypeHandler.h"
#include "Poco/Nullable.h"
#include "Poco/Data/Transaction.h"
#include "Poco/Data/DataException.h"
#include "Poco/Data/SQLite/SQLiteException.h"
#include "Poco/Tuple.h"
#include "Poco/Any.h"
#include "Poco/SharedPtr.h"
#include "Poco/DynamicAny.h"
#include "Poco/DateTime.h"
#include "Poco/Logger.h"
#include "Poco/Message.h"
#include "Poco/Thread.h"
#include "Poco/AutoPtr.h"
#include "Poco/Exception.h"
#include "Poco/RefCountedObject.h"
#include "Poco/Stopwatch.h"
#include "Poco/Delegate.h"

#include "oplog.h"
#include <thread>


#include "../../common/string_util.h"
#include "../../common/time_util.h"

using namespace Poco::Data::Keywords;
using Poco::Data::Session;
using Poco::Data::Statement;
using Poco::Data::RecordSet;
using Poco::Data::Column;
using Poco::Data::Row;
using Poco::Data::SQLChannel;
using Poco::Data::LimitException;
using Poco::Data::CLOB;
using Poco::Data::Date;
using Poco::Data::Time;
using Poco::Data::Transaction;
using Poco::Data::AbstractExtractionVec;
using Poco::Data::AbstractExtractionVecVec;
using Poco::Data::AbstractBindingVec;
using Poco::Data::NotConnectedException;
using Poco::Data::SQLite::Notifier;
using Poco::Nullable;
using Poco::Tuple;
using Poco::Any;
using Poco::AnyCast;
using Poco::DynamicAny;
using Poco::DateTime;
using Poco::Logger;
using Poco::Message;
using Poco::AutoPtr;
using Poco::Thread;
using Poco::format;
using Poco::InvalidAccessException;
using Poco::RangeException;
using Poco::BadCastException;
using Poco::NotFoundException;
using Poco::NullPointerException;
using Poco::TimeoutException;
using Poco::NotImplementedException;
using Poco::Data::SQLite::ConstraintViolationException;
using Poco::Data::SQLite::ParameterCountMismatchException;
using Poco::Int32;
using Poco::Int64;
using Poco::Dynamic::Var;
using Poco::Data::SQLite::Utility;
using Poco::delegate;


OpLog *OpLog::m_pInstance = nullptr;
OpLog::CGarbo OpLog::gc;

OpLog::OpLog() {
    Poco::Data::SQLite::Connector::registerConnector();
}

OpLog::~OpLog() {
    Poco::Data::SQLite::Connector::unregisterConnector();
}

OpLog *OpLog::Instance() {
    if (m_pInstance != nullptr) {
        return m_pInstance;
    }
    m_pInstance = new OpLog();
    return m_pInstance;
}

E_ERROR OpLog::Init(const string &dbFile) {
    m_dbFile = dbFile;

    Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
        return ERROR_CONNECT_TIMEOUT;
    }
    tmp.setConnectionTimeout(5);
    if (!tmp.isConnected()) {
        return ERROR_CONNECT_FAIL;
    }

    tmp << "CREATE TABLE IF NOT EXISTS oplog ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT ,"
           "user varchar(32) NOT NULL ,"
           "time varchar(32) NOT NULL ,"
           "module varchar(64) NOT NULL ,"
           "type smallint(6) NOT NULL ,"
           "ip varchar(16) NOT NULL ,"
           "desc varchar(100) NOT NULL,"
           "result varchar(6) NOT NULL ,"
           "args varchar(512)"
           ")", now;

}

void OpLog::writeOpLog(S_OpLog &op) {
    try {
        Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            return;
        }
        tmp.setConnectionTimeout(5);
        if (!tmp.isConnected()) {
            return;
        }

        tmp << "INSERT INTO oplog(user, time, module, type, ip, desc, result, args) VALUES(?, ?, ?, ?, ?, ?, ?, ?)", use(op.user), use(op.time), use(op.module), use(op.type), use(op.ip), use(
                op.desc), use(op.result), use(op.args), now;
    } catch (const std::exception &e) {
        return;
    }
    return;
}

void OpLog::writeOpLog(const string &user, const string &module, const string &type, const string &ip, const string &desc, const string &result, const string &args) {
    auto opLogFunc = [=]() {
        S_OpLog op;
        op.user = user;
        op.module = module;
        op.type = type;
        op.time = GetSystemTime();
        op.desc = desc;
        op.result = result;
        op.ip = ip;
        op.args = args;
        if (containString(op.ip, ":")) {
            op.ip = splitString(op.ip, ":")[0];
        }
        writeOpLog(op);
    };
    thread t(opLogFunc);
    t.detach();
    return;
}

E_ERROR OpLog::getOpLog(S_OpLogResult &result, const string &user, const string &timeGt, const string &timeLt, const string &desc, int pageStart, int pageSize, int &resultCount) {
    if (pageSize <= 0) {
        pageStart = 1;
    }
    try {
        Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
        if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
            return ERROR_CONNECT_TIMEOUT;
        }
        tmp.setConnectionTimeout(5);
        if (!tmp.isConnected()) {
            return ERROR_CONNECT_FAIL;
        }

        string user2, timeGt2, timeLt2, desc2;
        if (user.size() == 0) {
            user2 = "%%";
        } else {
            user2 = "%" + user + "%";
        }
        if (timeGt.size() == 0) {
            timeGt2 = "0000-00-00 00:00:00";
        } else {
            timeGt2 = timeGt;
        }

        if (timeLt.size() == 0) {
            timeLt2 = "9999-12-31 23:59:59";
        } else {
            timeLt2 = timeLt;
        }

        if (desc.size() == 0) {
            desc2 = "%%";
        } else {
            desc2 = "%" + desc + "%";
        }

        tmp << "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE ? AND time > ? AND time < ? AND desc LIKE ? ORDER BY time DESC;", use(user2), use(timeGt2), use(
                timeLt2), use(desc2),
                into(result.id), into(result.user), into(result.time), into(result.module), into(result.type), into(result.ip), into(result.desc), into(result.result), into(result.args), now;
        resultCount = result.id.size();
        if (resultCount == 0) {
            Errorf("cannot found");
            return ERROR_READ_FAIL;
        }
        int size = resultCount;
        if (size > pageSize) {
            size = pageSize;
        }
        int start = (pageStart - 1) * pageSize;
        tmp << "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE ? AND time > ? AND time < ? AND desc LIKE ? ORDER BY time DESC LIMIT ?, ?;",
                use(user2), use(timeGt2), use(timeLt2), use(desc2), use(start), use(size),
                into(result.id), into(result.user), into(result.time), into(result.module), into(result.type), into(result.ip), into(result.desc), into(result.result), into(result.args), now;
    } catch (const std::exception &e) {
        Errorf("getOpLog exception:%s", e.what());
        return ERROR_WRITE_FAIL;
    }
    return ERROR_NONE;
}

#if 0
int main(){
    S_OpLog op;

    op.user = "admin";
    op.module = "配置";
    op.type = "更新";
    op.time = "2019-08-07";
    op.ip = "127.0.0.1";
    op.desc = "示例";
    op.result = "成功";
    op.args = "";

    OpLog::Instance()->Init("oplog.db");

    OpLog::Instance()->writeOpLog(op);

    S_OpResult opResult;
    OpLog::Instance()->getOpLog(opResult, "admin", "2018-00-00 00:00:00", "2020-00-00 00:00:00", "%示%");

    return 0;
}
#endif