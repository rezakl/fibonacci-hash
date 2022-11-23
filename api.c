/**
 * @file api.c
 * @brief Main CGI Application Entry Point
 *
 * Primary executable for CGI deployment. Validates the CGI environment,
 * demonstrates Fibonacci hash map operations, and provides hooks for
 * HTTP request parsing and dynamic shared library execution.
 *
 * Build: gcc -o api api.c kv_map.c http_request.c lib_func.c \
 *            -Wall -ansi -std=c99 -pedantic -D_FORTIFY_SOURCE=2 -fstack-protector-strong -O2 -ldl
 *
 * Deployment:
 * - Place in web server cgi-bin directory
 * - Ensure execute permissions (chmod +x api)
 * - Set API_LIBRARY_PATH environment variable for .so loading
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "http_request.h"
#include "kv_map.h"
#include "lib_func.h"

/* ========================================================================
 * Constants
 * ======================================================================== */

#define CGI_REQUIRED_ENV "GATEWAY_INTERFACE"

/* ========================================================================
 * Helper Functions
 * ======================================================================== */

/**
 * @brief Print all key-value pairs in a map for debugging
 */
static void kv_debug_print(const kv_addr *map, const char *label)
{
    if (!map) return;

    int count = kv_get_count(map);
    kv_addr *list = kv_get_list(map);

    printf("%s: %d entries\n", label ? label : "Map", count);

    for (int i = 0; i < count; i++) {
        kv_t *kv = (kv_t*) list[i];
        if (kv && kv->key && kv->value) {
            printf("  [%d] %s = %s\n", i, kv->key, kv->value);
        }
    }
}

/**
 * @brief Demonstrate Fibonacci hash map insertion, update, and collision handling
 */
static void kv_map_demo(void)
{
    printf("\n=== Fibonacci Hash Map Demo ===\n");

    kv_addr *map = kv_new();
    if (!map) {
        fprintf(stderr, "Failed to create hash map\n");
        return;
    }

    kv_set(map, "name", "John Doe");
    kv_set(map, "eman", "Joko Tulalit");
    kv_set(map, "address", "Semarang");
    kv_set(map, "phone", "+62812243718");
    kv_set(map, "nophe", "+62877743500");

    /* Update existing key */
    kv_set(map, "name", "Joko Surono");
    kv_set(map, "name", "Joko Surono");

    /* Retrieve and print entries */
    const char *phone = kv_get(map, "phone");
    const char *nophe = kv_get(map, "nophe");
    const char *name  = kv_get(map, "name");

    printf("phone: %s\n", phone ? phone : "NOT FOUND");
    printf("nophe: %s\n", nophe ? nophe : "NOT FOUND");
    printf("name : %s\n", name  ? name  : "NOT FOUND");

    kv_debug_print(map, "Final Map");

    kv_destroy(map);
}

/* ========================================================================
 * Main Entry Point
 * ======================================================================== */

int main(int argc, char **argv, char **envp)
{
    (void) argc;
    (void) argv;
    (void) envp;

    if (getenv(CGI_REQUIRED_ENV) == NULL) {
        printf("Content-Type: text/plain\r\n\r\n");
        printf("ERROR: This application must run as CGI.\n");
        printf("Required environment variable '%s' not found.\n", CGI_REQUIRED_ENV);
        return 1;
    }

    printf("Content-Type: text/plain\r\n\r\n");
    printf("=== POSIX C CGI Backend ===\n");
    printf("Build: %s %s\n", __DATE__, __TIME__);

    /* 1. Fibonacci Hash Map Demo */
    kv_map_demo();

    /* 2. HTTP Request Parsing (enable when testing CGI GET/POST requests) */
    /*
    kv_addr *http_map = kv_new();
    if (http_map) {
        if (http_parse_request(http_map) == 0) {
            kv_debug_print(http_map, "HTTP Request Parameters");
        }
        kv_destroy(http_map);
    }
    */

    /* 3. Dynamic Library Loading Demo (enable when .so modules are deployed) */
    /*
    const char *lib_path = getenv("API_LIBRARY_PATH");
    if (lib_path) {
        char full_path[512];
        sprintf(full_path, "%.480s/user.so", lib_path);

        char *result = NULL;
        if (lib_func(full_path, "get_user_name", &result, "test") == 0) {
            printf("\nuser.so result: %s\n", result);
            lib_func_free(result);
        }
    }
    */

    printf("\n=== Request Processing Complete ===\n");
    return 0;
}
