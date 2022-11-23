/**
 * @file kv_map_test.c
 * @brief Standalone Smoke Test for kv_map
 *
 * Minimal smoke test verifying insertion and lookup of environment-style
 * key-value pairs in kv_map.
 *
 * Build: gcc -o kv_map_test kv_map_test.c kv_map.c -Wall -ansi -std=c99 -pedantic
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include "kv_map.h"

int main(void)
{
    kv_addr *index_map = kv_new();
    if (!index_map) {
        fprintf(stderr, "ERROR: Failed to initialize kv_map\n");
        return 1;
    }

    kv_set(index_map, "PATH", "/usr/bin:/usr/local/bin");
    kv_set(index_map, "LD_LIBRARY_PATH", "/lib:/usr/lib");
    kv_set(index_map, "TEST_NAME", "supertest");

    const char *path = kv_get(index_map, "PATH");
    const char *ld_path = kv_get(index_map, "LD_LIBRARY_PATH");
    const char *test_name = kv_get(index_map, "TEST_NAME");

    printf(">> PATH = %s\n", path ? path : "(null)");
    printf(">> LD_LIBRARY_PATH = %s\n", ld_path ? ld_path : "(null)");
    printf(">> TEST_NAME = %s\n", test_name ? test_name : "(null)");

    kv_destroy(index_map);
    return 0;
}
