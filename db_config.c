/**
 * @file db_config.c
 * @brief Database Configuration Shared Library
 *
 * Provides database connection parameters via a dynamically loaded symbol.
 * Separating configuration into its own shared object isolates credentials
 * from core CGI application binaries.
 *
 * Build: gcc -shared -fPIC -o db_conf.so db_config.c
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <string.h>

/**
 * @brief Retrieve database connection parameters
 *
 * Intended to be loaded dynamically via dlopen/dlsym from the application.
 * In production, replace default values with reads from a protected file
 * or environment variables.
 *
 * @param[out] host Database hostname (buffer size >= 256)
 * @param[out] user Database username (buffer size >= 50)
 * @param[out] pwd  Database password (buffer size >= 50)
 * @param[out] db   Database name (buffer size >= 50)
 * @return 0 on success, -1 if any output pointer is NULL
 */
int get_db_conf(char *host, char *user, char *pwd, char *db)
{
    if (!host || !user || !pwd || !db) return -1;

    const char *def_host = "localhost";
    const char *def_user = "root";
    const char *def_pwd  = "root";
    const char *def_db   = "mydb";

    strncpy(host, def_host, 255);
    host[255] = '\0';

    strncpy(user, def_user, 49);
    user[49] = '\0';

    strncpy(pwd, def_pwd, 49);
    pwd[49] = '\0';

    strncpy(db, def_db, 49);
    db[49] = '\0';

    return 0;
}
