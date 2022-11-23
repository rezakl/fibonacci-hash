/**
 * @file user.c
 * @brief User Business Logic Shared Library
 *
 * Example user management module loaded dynamically at runtime.
 * Demonstrates the modular shared library pattern for CGI endpoints.
 *
 * Build: gcc -shared -fPIC -o user.so user.c lib_func.c -I.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kv_list.h"
#include "lib_func.h"

/* ========================================================================
 * Public API (Exported Symbols)
 * ======================================================================== */

/**
 * @brief Retrieve sample user information and resolved DB library path
 *
 * Demonstrates building a kv_list_t payload and resolving sibling
 * shared libraries via the API_LIBRARY_PATH environment variable.
 *
 * @param param Optional input parameter string
 * @return Newly allocated kv_list_t* containing user fields (caller frees via kv_destroy_list)
 */
kv_list_t* get_user_name(const char *param)
{
    (void) param;

    kv_list_t *data = kv_init();
    if (!data) return NULL;

    kv_add(data, "name", "Michel Busty");

    char route_lib[256];
    route_lib[0] = '\0';

    const char *lib_path = getenv("API_LIBRARY_PATH");
    if (lib_path) {
        size_t max_prefix = sizeof(route_lib) - sizeof("/db.so");
        strncpy(route_lib, lib_path, max_prefix);
        route_lib[max_prefix] = '\0';
        strcat(route_lib, "/db.so");
    } else {
        strcpy(route_lib, "./db.so");
    }

    fprintf(stderr, "user.so: Resolved db.so path = %s\n", route_lib);
    kv_add(data, "route_lib", route_lib);

    return data;
}
