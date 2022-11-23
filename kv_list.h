/**
 * @file kv_list.h
 * @brief Legacy Key-Value List Interface (Compatibility Layer)
 *
 * Provides the kv_list_t interface for backward compatibility with
 * shared library modules expecting the original kv_list API (user.c, db.c).
 * New code should use kv_map.h directly.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#ifndef KV_LIST_H
#define KV_LIST_H

#include <stdlib.h>
#include <string.h>
#include "kv_map.h"

/* ========================================================================
 * Compatibility Types
 * ======================================================================== */

/**
 * @struct kv_list
 * @brief Legacy list structure (mirrors kv_info_t layout)
 */
typedef struct kv_list {
    kv_addr *list;  /**< Array of kv_t pointers stored as kv_addr */
    int count;      /**< Number of entries in list */
} kv_list_t;

/* ========================================================================
 * Compatibility Functions
 * ======================================================================== */

/**
 * @brief Duplicate a null-terminated string using standard C99 malloc/strcpy
 */
static inline char* kv_strdup_c99(const char *s)
{
    if (!s) return NULL;
    size_t len = strlen(s);
    char *copy = (char*) malloc(len + 1);
    if (copy) {
        memcpy(copy, s, len + 1);
    }
    return copy;
}

/**
 * @brief Initialize an empty legacy key-value list
 * @return Newly allocated kv_list_t (caller must free via kv_destroy_list)
 */
static inline kv_list_t* kv_init(void)
{
    return (kv_list_t*) calloc(1, sizeof(kv_list_t));
}

/**
 * @brief Append a key-value pair to a legacy list
 *
 * @param data List created by kv_init()
 * @param key Null-terminated key string
 * @param value Null-terminated value string
 */
static inline void kv_add(kv_list_t *data, const char *key, const char *value)
{
    if (!data || !key || !value) return;

    kv_addr *new_list = (kv_addr*) realloc(data->list,
                                            (size_t)(data->count + 1) * sizeof(kv_addr));
    if (!new_list) return;
    data->list = new_list;

    kv_t *kv = (kv_t*) malloc(sizeof(kv_t));
    if (!kv) return;

    kv->key = kv_strdup_c99(key);
    kv->value = kv_strdup_c99(value);
    if (!kv->key || !kv->value) {
        free(kv->key);
        free(kv->value);
        free(kv);
        return;
    }

    data->list[data->count] = (kv_addr) kv;
    data->count++;
}

/**
 * @brief Free a legacy list and all contained entries
 * @param data List to destroy (NULL-safe)
 */
static inline void kv_destroy_list(kv_list_t *data)
{
    if (!data) return;

    for (int i = 0; i < data->count; i++) {
        kv_t *kv = (kv_t*) data->list[i];
        if (kv) {
            free(kv->key);
            free(kv->value);
            free(kv);
        }
    }
    free(data->list);
    free(data);
}

#endif /* KV_LIST_H */
