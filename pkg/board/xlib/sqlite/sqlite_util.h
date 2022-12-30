#ifndef XBROTHER_SQLITE_H
#define XBROTHER_SQLITE_H

#include "sqlite/include/SQLiteCpp.h"
#include "typedef.h"
using namespace SQLite;
using namespace std;
Database CreateDb(const string &dbPath);
E_ERROR CreateTable(Database &db, const string &tableName, const string &desc);
void DropTable(Database &db, const string &tableName);

#endif //XBROTHER_SQLITE_H