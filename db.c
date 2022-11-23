/**
 * @file db.c
 * @brief Database Operations Shared Library (MariaDB/MySQL)
 *
 * Provides database connectivity and query execution routines packaged as a
 * dynamically loadable module (.so/.dll) backed by MariaDB Connector/C.
 *
 * Build: gcc -shared -fPIC -o db.so db.c -I/usr/include/mariadb -lmariadb
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <mysql.h>

#include "kv_list.h"

/* ========================================================================
 * Internal State & Helpers
 * ======================================================================== */

static MYSQL *g_mysql = NULL;  /**< Module-scoped MySQL connection handle */

static int db_init_connection(void)
{
    if (g_mysql) {
        mysql_close(g_mysql);
    }
    g_mysql = mysql_init(NULL);
    return g_mysql ? 0 : -1;
}

/**
 * @brief Close active database connection and reset handle
 */
void db_cleanup(void)
{
    if (g_mysql) {
        mysql_close(g_mysql);
        g_mysql = NULL;
    }
}

/* ========================================================================
 * Public API (Exported Symbols)
 * ======================================================================== */

/**
 * @brief Get MariaDB/MySQL client library version
 *
 * @return Newly allocated kv_list_t* containing key "result" with client version
 *         (caller frees via kv_destroy_list), or NULL on allocation failure
 */
kv_list_t* db_get_client_version(void)
{
    kv_list_t *data = kv_init();
    if (!data) return NULL;

    const char *ver = mysql_get_client_info();
    char version_buf[255];
    strncpy(version_buf, ver ? ver : "unknown", sizeof(version_buf) - 1);
    version_buf[sizeof(version_buf) - 1] = '\0';

    kv_add(data, "result", version_buf);
    fprintf(stderr, "DB Client Version: %s\n", version_buf);
    return data;
}

/**
 * @brief Connect to database, execute SQL statement, and summarize result
 *
 * @param[out] result Output buffer for status/summary string (size >= 256)
 * @param host Database hostname or IP
 * @param user Database username
 * @param passwd Database password
 * @param db Target schema/database name
 * @param stmt_str SQL query string to execute
 * @return 0 on success, negative error code on failure
 * @retval  0 Query executed successfully
 * @retval -1 Invalid arguments or mysql_init failure
 * @retval -2 Connection failed (mysql_real_connect)
 * @retval -3 Autocommit configuration failed
 * @retval -4 Query execution failed (mysql_query)
 * @retval -5 Result retrieval failed (mysql_store_result)
 */
int db_query(char *result, const char *host, const char *user,
             const char *passwd, const char *db, const char *stmt_str)
{
    if (!result || !host || !user || !passwd || !db || !stmt_str) {
        return -1;
    }

    result[0] = '\0';

    if (db_init_connection() != 0) {
        strncpy(result, "INIT ERROR: mysql_init failed", 255);
        result[255] = '\0';
        return -1;
    }

    if (mysql_real_connect(g_mysql, host, user, passwd, db, 0, NULL, 0) == NULL) {
        sprintf(result, "CONNECT ERROR: %.230s", mysql_error(g_mysql));
        db_cleanup();
        return -2;
    }

    if (mysql_autocommit(g_mysql, 1) != 0) {
        sprintf(result, "AUTOCOMMIT ERROR: %.230s", mysql_error(g_mysql));
        db_cleanup();
        return -3;
    }

    if (mysql_query(g_mysql, stmt_str) != 0) {
        sprintf(result, "QUERY ERROR: %.235s", mysql_error(g_mysql));
        db_cleanup();
        return -4;
    }

    MYSQL_RES *res = mysql_store_result(g_mysql);
    if (res == NULL) {
        unsigned int err = mysql_errno(g_mysql);
        if (err == 0) {
            sprintf(result, "OK: %llu rows affected",
                    (unsigned long long) mysql_affected_rows(g_mysql));
        } else {
            sprintf(result, "RESULT ERROR: %.235s", mysql_error(g_mysql));
        }
        db_cleanup();
        return (err == 0) ? 0 : -5;
    }

    unsigned long long row_count = (unsigned long long) mysql_num_rows(res);
    sprintf(result, "OK: %llu rows returned, %u columns",
            row_count, mysql_num_fields(res));

    fprintf(stderr, "MYSQL: row_count = %llu\n", row_count);

    mysql_free_result(res);
    db_cleanup();
    return 0;
}
