/**
 * @file test.c
 * @brief Comprehensive Unit Test Suite
 *
 * Tests all core components of the CGI backend:
 * - kv_map (Fibonacci hash, CRUD operations, collision probing, NULL safety)
 * - http_request (query string parsing, special characters, multiple '=')
 * - lib_func (integration placeholder for dynamic shared libraries)
 *
 * Build (Linux/MSYS2):
 *   gcc -o test test.c kv_map.c http_request.c lib_func.c \
 *       -ldl -Wall -ansi -std=c99 -pedantic
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kv_map.h"
#include "http_request.h"
#include "lib_func.h"

/* ========================================================================
 * Test Utilities
 * ======================================================================== */

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (cond) { \
            printf("  PASS: %s\n", msg); \
            tests_passed++; \
        } else { \
            printf("  FAIL: %s\n", msg); \
            tests_failed++; \
        } \
    } while (0)

#define TEST_STR_EQ(actual, expected, msg) \
    do { \
        const char *_act = (actual); \
        TEST_ASSERT(_act != NULL && strcmp(_act, (expected)) == 0, msg); \
    } while (0)

/* ========================================================================
 * kv_map Tests
 * ======================================================================== */

static void test_kv_map_basic(void)
{
    printf("\n--- kv_map Basic Tests ---\n");

    kv_addr *map = kv_new();
    TEST_ASSERT(map != NULL, "kv_new returns non-NULL");

    kv_set(map, "key1", "value1");
    TEST_STR_EQ(kv_get(map, "key1"), "value1", "kv_set/kv_get single entry");

    kv_set(map, "key2", "value2");
    TEST_STR_EQ(kv_get(map, "key2"), "value2", "kv_set/kv_get second entry");
    TEST_STR_EQ(kv_get(map, "key1"), "value1", "First entry unchanged");

    TEST_ASSERT(kv_get_count(map) == 2, "kv_get_count returns 2");

    kv_destroy(map);
    TEST_ASSERT(1, "kv_destroy completes without crash");
}

static void test_kv_map_update_and_collision(void)
{
    printf("\n--- kv_map Update & Collision Tests ---\n");

    kv_addr *map = kv_new();

    kv_set(map, "name", "Alice");
    kv_set(map, "name", "Bob");
    TEST_STR_EQ(kv_get(map, "name"), "Bob", "Update existing key");

    kv_set(map, "name", "Charlie");
    TEST_STR_EQ(kv_get(map, "name"), "Charlie", "Update again");
    TEST_ASSERT(kv_get_count(map) == 1, "Count remains 1 after updates");

    /* Anagrams that may hash to same slot ('phone' and 'nophe' or 'name' and 'eman') */
    kv_set(map, "eman", "Joko");
    kv_set(map, "phone", "+62812243718");
    kv_set(map, "nophe", "+62877743500");
    TEST_STR_EQ(kv_get(map, "name"), "Charlie", "Original key preserved on collision");
    TEST_STR_EQ(kv_get(map, "eman"), "Joko", "Colliding key stored via probing");
    TEST_STR_EQ(kv_get(map, "phone"), "+62812243718", "phone retrieved accurately");
    TEST_STR_EQ(kv_get(map, "nophe"), "+62877743500", "nophe retrieved accurately");

    kv_destroy(map);
}

static void test_kv_map_empty_handling(void)
{
    printf("\n--- kv_map Empty/NULL Handling ---\n");

    kv_addr *map = kv_new();

    kv_set(map, "", "value");
    kv_set(map, "key", "");
    kv_set(map, "", "");
    TEST_ASSERT(kv_get_count(map) == 0, "Empty strings rejected");

    kv_set(NULL, "key", "value");
    kv_set(map, NULL, "value");
    kv_set(map, "key", NULL);
    TEST_ASSERT(1, "NULL pointers handled gracefully");

    TEST_ASSERT(kv_get(NULL, "key") == NULL, "kv_get NULL map returns NULL");
    TEST_ASSERT(kv_get(map, NULL) == NULL, "kv_get NULL key returns NULL");
    TEST_ASSERT(kv_get(map, "nonexistent") == NULL, "kv_get missing key returns NULL");

    kv_destroy(map);
}

static void test_kv_map_fibonacci_hash(void)
{
    printf("\n--- kv_map Fibonacci Hash Tests ---\n");

    int h1 = kv_fibonacci_hash("name");
    int h2 = kv_fibonacci_hash("eman");
    int h3 = kv_fibonacci_hash("email");

    printf("  hash('name')  = %d\n", h1);
    printf("  hash('eman')  = %d\n", h2);
    printf("  hash('email') = %d\n", h3);

    TEST_ASSERT(h1 >= 1 && h1 < 5120, "Hash in valid slot range [1, 5119]");
    TEST_ASSERT(h2 >= 1 && h2 < 5120, "Hash in valid slot range [1, 5119]");
    TEST_ASSERT(h3 >= 1 && h3 < 5120, "Hash in valid slot range [1, 5119]");

    TEST_ASSERT(kv_fibonacci_hash("a") == -1, "Single char returns -1");
    TEST_ASSERT(kv_fibonacci_hash("") == -1, "Empty string returns -1");
    TEST_ASSERT(kv_fibonacci_hash(NULL) == -1, "NULL returns -1");
}

/* ========================================================================
 * http_request Tests
 * ======================================================================== */

static void test_http_parse_query_string(void)
{
    printf("\n--- http_request Query String Tests ---\n");

    kv_addr *map = kv_new();

    http_parse_query_string(map, "name=John&age=30");
    TEST_STR_EQ(kv_get(map, "name"), "John", "Parse simple key=value");
    TEST_STR_EQ(kv_get(map, "age"), "30", "Parse second pair");
    TEST_ASSERT(kv_get_count(map) == 2, "Count is 2");
    kv_destroy(map);

    map = kv_new();
    http_parse_query_string(map, "data=key=value&other=test");
    TEST_STR_EQ(kv_get(map, "data"), "key=value", "Value with '=' preserved");
    TEST_STR_EQ(kv_get(map, "other"), "test", "Second pair parsed");
    kv_destroy(map);

    map = kv_new();
    http_parse_query_string(map, "path=/usr/bin&query=a+b");
    TEST_STR_EQ(kv_get(map, "path"), "/usr/bin", "Slash in value");
    TEST_STR_EQ(kv_get(map, "query"), "a+b", "Plus in value");
    kv_destroy(map);
}

/* ========================================================================
 * lib_func Tests
 * ======================================================================== */

static void test_lib_func(void)
{
    printf("\n--- lib_func Tests ---\n");
    char *res = NULL;
    TEST_ASSERT(lib_func(NULL, "fn", &res, "") == -1, "NULL filename rejected");
    printf("  INFO: Dynamic module integration requires built .so files\n");
}

/* ========================================================================
 * Main Test Runner
 * ======================================================================== */

int main(void)
{
    printf("========================================\n");
    printf("  POSIX C CGI Backend - Test Suite\n");
    printf("========================================\n");

    test_kv_map_basic();
    test_kv_map_update_and_collision();
    test_kv_map_empty_handling();
    test_kv_map_fibonacci_hash();
    test_http_parse_query_string();
    test_lib_func();

    printf("\n========================================\n");
    printf("  Test Results: %d passed, %d failed\n", tests_passed, tests_failed);
    printf("========================================\n");

    return (tests_failed == 0) ? 0 : 1;
}
