#include "../include/mysqlite.h"
#include <stdio.h>
#include <sqlite3.h>

int init_sqlite()
{
    sqlite3* db;
    int ret = sqlite3_open("./studentinfo.db",&db);
    if(SQLITE_OK != ret)
    {
        fprintf(stderr,"open error:%s\n",sqlite3_errmsg(db));
        sqlite3_close(db);
        return 1;
    }
    return 1;
}