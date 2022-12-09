#include "common/sqlite.h"
#include "common/file.h"
Database CreateDb(const string &dbpath) {
    if (File::Exist(dbpath)) {
        Database db(dbpath, OPEN_READWRITE);
        return db;
    }
    Database db(dbpath, OPEN_CREATE | OPEN_READWRITE);
    return db;
}

EError CreateTable(Database &db, const string &tableName, const string &desc) {
    try {
        string dbpath = db.getFilename();
        if (!File::Exist(dbpath)) {
            return ErrorFileNotExist;
        }

        if (db.tableExists(tableName) || desc.size() == 0) {
            return ErrorParamError;
        }
        if (desc.size() == 0) {
            return ErrorParamError;
        }
        string sql = "CREATE TABLE " + tableName + "(" + desc + ")";
        db.exec(sql);
    } catch (exception &e) {
    }
    return ErrorNone;
}

void DropTable(Database &db, const string &tableName) {
    if (db.tableExists(tableName)) {
        db.exec("drop table " + tableName);
    }
}