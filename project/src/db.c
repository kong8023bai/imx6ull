#include "../include/db.h"
#include "../include/config.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sqlite3.h>

static sqlite3      *g_db       = NULL;
static sqlite3_stmt *g_stmt     = NULL;   /* sample 表 */
static sqlite3_stmt *g_stmt_stk = NULL;   /* stroke 表 */
static char          g_date[16] = {0};

/* 取 days 天前的日期串 "YYYYMMDD"，days=0 表示今天 */
static void date_str(int days, char *buf, size_t len)
{
    time_t now = time(NULL);
    struct tm tm;

    localtime_r(&now, &tm);
    tm.tm_mday -= days;          /* mktime 会自动处理跨月跨年 */
    tm.tm_isdst = -1;
    now = mktime(&tm);
    localtime_r(&now, &tm);
    strftime(buf, len, "%Y%m%d", &tm);
}

static void db_purge(void)
{
    char cutoff[16];
    sqlite3_stmt *st = NULL;

    date_str(DB_KEEP_DAYS - 1, cutoff, sizeof(cutoff));

    if (SQLITE_OK != sqlite3_prepare_v2(g_db,
            "SELECT name FROM sqlite_master WHERE type='table' "
            "AND (name LIKE 'sample_%' OR name LIKE 'stroke_%' OR name LIKE 'data_%');",
            -1, &st, NULL))
        return;

    while (SQLITE_ROW == sqlite3_step(st))
    {
        const char *name = (const char *)sqlite3_column_text(st, 0);
        const char *d8 = NULL;
        char sql[128];
        int  i, ok = 1;

        if (NULL == name) continue;

        if      (0 == strncmp(name, "sample_", 7)) d8 = name + 7;
        else if (0 == strncmp(name, "stroke_", 7)) d8 = name + 7;
        else if (0 == strncmp(name, "data_",   5)) d8 = name + 5;
        else continue;

        if (strlen(d8) != 8) continue;          /* 必须是 8 位日期 */
        for (i = 0; i < 8; i++)
            if (d8[i] < '0' || d8[i] > '9') { ok = 0; break; }
        if (!ok) continue;

        if (strcmp(d8, cutoff) < 0)
        {
            snprintf(sql, sizeof(sql), "DROP TABLE IF EXISTS %s;", name);
            if (SQLITE_OK == sqlite3_exec(g_db, sql, NULL, NULL, NULL))
                printf("[db] 清理旧表 %s\n", name);
        }
    }
    sqlite3_finalize(st);
}

/* 首次调用或跨天时：建两张表并重新 prepare。返回 0 成功 */
static int db_ensure(void)
{
    char today[16], sql[512];

    date_str(0, today, sizeof(today));
    if (0 == strcmp(today, g_date)) return 0;          /* 同一天，直接返回 */

    if (NULL != g_stmt)     { sqlite3_finalize(g_stmt);     g_stmt = NULL; }
    if (NULL != g_stmt_stk) { sqlite3_finalize(g_stmt_stk); g_stmt_stk = NULL; }

    /* ---- 采样表：一采样点一行 ---- */
    snprintf(sql, sizeof(sql),
        "CREATE TABLE IF NOT EXISTS sample_%s ("
        "id       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "ts       INTEGER NOT NULL,"
        "tstr     TEXT    NOT NULL,"
        "pressure REAL,"
        "stroke   REAL,"
        "freq     REAL,"
        "area     REAL);", today);
    if (SQLITE_OK != sqlite3_exec(g_db, sql, NULL, NULL, NULL))
    {
        printf("[db] create sample failed: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    snprintf(sql, sizeof(sql),
        "INSERT INTO sample_%s (ts,tstr,pressure,stroke,freq,area) "
        "VALUES (?,?,?,?,?,?);", today);
    if (SQLITE_OK != sqlite3_prepare_v2(g_db, sql, -1, &g_stmt, NULL))
    {
        printf("[db] prepare sample failed: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    /* ---- 周期表：一个冲程一行 ---- */
    snprintf(sql, sizeof(sql),
        "CREATE TABLE IF NOT EXISTS stroke_%s ("
        "id        INTEGER PRIMARY KEY AUTOINCREMENT,"
        "ts_start  INTEGER NOT NULL,"
        "ts_end    INTEGER NOT NULL,"
        "tstr      TEXT    NOT NULL,"
        "f_max     REAL,"
        "f_min     REAL,"
        "stroke    REAL,"
        "area      REAL,"
        "points    INTEGER,"
        "reason    INTEGER);", today);
    if (SQLITE_OK != sqlite3_exec(g_db, sql, NULL, NULL, NULL))
    {
        printf("[db] create stroke failed: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    snprintf(sql, sizeof(sql),
        "INSERT INTO stroke_%s (ts_start,ts_end,tstr,f_max,f_min,stroke,area,points,reason) "
        "VALUES (?,?,?,?,?,?,?,?,?);", today);
    if (SQLITE_OK != sqlite3_prepare_v2(g_db, sql, -1, &g_stmt_stk, NULL))
    {
        printf("[db] prepare stroke failed: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    strncpy(g_date, today, sizeof(g_date) - 1);
    printf("[db] 使用表 sample_%s / stroke_%s\n", today, today);

    db_purge();
    return 0;
}

int db_init(void)
{
    if (SQLITE_OK != sqlite3_open_v2(DB_PATH, &g_db,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
            NULL))
    {
        printf("[db] open %s failed: %s\n", DB_PATH,
               g_db ? sqlite3_errmsg(g_db) : "null");
        if (g_db) sqlite3_close(g_db);
        g_db = NULL;
        return -1;
    }

    sqlite3_exec(g_db, "PRAGMA journal_mode=WAL;",   NULL, NULL, NULL);
    sqlite3_exec(g_db, "PRAGMA synchronous=NORMAL;", NULL, NULL, NULL);
    sqlite3_exec(g_db, "PRAGMA busy_timeout=3000;",  NULL, NULL, NULL);

    printf("[db] opened %s, 保留 %d 天\n", DB_PATH, DB_KEEP_DAYS);
    return 0;
}

int db_insert(const struct msgdata *d)
{
    char tstr[32];
    struct tm tmv;
    time_t ts;

    if (NULL == g_db) return -1;
    if (0 != db_ensure()) return -1;
    if (NULL == g_stmt) return -1;

    tmv = d->tim;
    tmv.tm_isdst = -1;
    ts = mktime(&tmv);

    snprintf(tstr, sizeof(tstr), "%04d-%02d-%02d %02d:%02d:%02d",
             d->tim.tm_year + 1900, d->tim.tm_mon + 1, d->tim.tm_mday,
             d->tim.tm_hour, d->tim.tm_min, d->tim.tm_sec);

    sqlite3_bind_int64 (g_stmt, 1, (sqlite3_int64)ts);
    sqlite3_bind_text  (g_stmt, 2, tstr, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(g_stmt, 3, d->pressure);
    sqlite3_bind_double(g_stmt, 4, d->stroke);
    sqlite3_bind_double(g_stmt, 5, d->freq);
    sqlite3_bind_double(g_stmt, 6, d->area);

    if (SQLITE_DONE != sqlite3_step(g_stmt))
    {
        printf("[db] insert failed: %s\n", sqlite3_errmsg(g_db));
        sqlite3_reset(g_stmt);
        return -1;
    }
    sqlite3_reset(g_stmt);
    return 0;
}

int db_insert_stroke(const struct stroke_rec *r)
{
    char tstr[32];
    struct tm tmv;
    time_t t;

    if (NULL == g_db) return -1;
    if (0 != db_ensure()) return -1;
    if (NULL == g_stmt_stk) return -1;

    t = (time_t)r->ts_end;
    localtime_r(&t, &tmv);
    snprintf(tstr, sizeof(tstr), "%04d-%02d-%02d %02d:%02d:%02d",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             tmv.tm_hour, tmv.tm_min, tmv.tm_sec);

    sqlite3_bind_int64 (g_stmt_stk, 1, (sqlite3_int64)r->ts_start);
    sqlite3_bind_int64 (g_stmt_stk, 2, (sqlite3_int64)r->ts_end);
    sqlite3_bind_text  (g_stmt_stk, 3, tstr, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(g_stmt_stk, 4, r->f_max);
    sqlite3_bind_double(g_stmt_stk, 5, r->f_min);
    sqlite3_bind_double(g_stmt_stk, 6, r->stroke);
    sqlite3_bind_double(g_stmt_stk, 7, r->area);
    sqlite3_bind_int   (g_stmt_stk, 8, r->points);
    sqlite3_bind_int   (g_stmt_stk, 9, r->reason);

    if (SQLITE_DONE != sqlite3_step(g_stmt_stk))
    {
        printf("[db] insert stroke failed: %s\n", sqlite3_errmsg(g_db));
        sqlite3_reset(g_stmt_stk);
        return -1;
    }
    sqlite3_reset(g_stmt_stk);
    return 0;
}

void db_close(void)
{
    if (NULL != g_stmt)     { sqlite3_finalize(g_stmt);     g_stmt = NULL; }
    if (NULL != g_stmt_stk) { sqlite3_finalize(g_stmt_stk); g_stmt_stk = NULL; }
    if (NULL != g_db)       { sqlite3_close(g_db);          g_db = NULL; }
    printf("[db] closed\n");
}