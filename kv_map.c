/**
 * @file kv_map.c
 * @brief Implementation of Custom Key-Value Map with Fibonacci Hashing
 *
 * This module implements a hash map with two hashing strategies:
 * 1. Fibonacci Hashing (primary) - Pure Fibonacci-weighted multiplicative hash
 *    across all key characters (F0=0, F1=1, Fn=Fn-1+Fn-2 capped at 1,000,000)
 * 2. Additive Hashing (secondary) - Simple sum of normalized character values
 *
 * Memory Management:
 * - Hash table: Fixed 5120 slots (slot 0 reserved for metadata, slots 1..5119 for entries)
 * - Keys/Values: Dynamically allocated per entry
 * - Entry list: Dynamic array tracking all kv_t pointers for iteration and cleanup
 *
 * Collision Handling:
 * - Open addressing with linear probing across slots [1, KV_TABLE_SIZE - 1]
 * - Exact key comparison (strcmp) to distinguish matches from collisions
 * - Update-in-place for existing keys
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include "kv_map.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

/* ========================================================================
 * Constants
 * ======================================================================== */

#define KV_TABLE_SIZE       5120    /**< Total slots (slot 0 = metadata, 1..5119 = data) */
#define KV_DATA_SLOTS       (KV_TABLE_SIZE - 1) /**< Usable hash bucket count */
#define KV_MAX_KEY_LEN      128     /**< Maximum key length processed for hashing */
#define KV_METADATA_INDEX   0       /**< Slot 0 reserved for kv_info_t metadata */

/* ========================================================================
 * Internal Helper Functions
 * ======================================================================== */

/**
 * @brief Normalize a single character to hash contribution value
 *
 * Maps allowed characters to a compact positive range:
 *   '0'-'9' (48-57)  ->  1-10
 *   'A'-'Z' (65-90)  -> 11-36
 *   '_'     (95)     -> 37
 *   'a'-'z' (97-122) -> 38-63
 *   Other characters ->  0 (ignored)
 *
 * @param ch Input character (as unsigned int / int)
 * @return Normalized value (0-63)
 */
static int kv_normalize_char(int ch)
{
    if (ch >= '0' && ch <= '9')
        return ch - 47;
    if (ch >= 'A' && ch <= 'Z')
        return ch - 55;
    if (ch == '_')
        return 37;
    if (ch >= 'a' && ch <= 'z')
        return ch - 60;
    return 0;
}

/**
 * @brief Advance a slot index by one step with wraparound over [1, KV_TABLE_SIZE - 1]
 */
static int kv_next_slot(int slot)
{
    slot++;
    if (slot >= KV_TABLE_SIZE) {
        slot = 1;
    }
    return slot;
}

/* ========================================================================
 * Public API Implementation
 * ======================================================================== */

kv_addr* kv_new(void)
{
    kv_addr *index_map = (kv_addr*) calloc(KV_TABLE_SIZE, sizeof(kv_addr));
    if (!index_map) {
        return NULL;
    }

    kv_info_t *info = (kv_info_t*) malloc(sizeof(kv_info_t));
    if (!info) {
        free(index_map);
        return NULL;
    }

    info->list = NULL;
    info->count = 0;
    index_map[KV_METADATA_INDEX] = (kv_addr) info;

    return index_map;
}

void kv_destroy(kv_addr *index_map)
{
    if (!index_map) return;

    kv_info_t *info = (kv_info_t*) index_map[KV_METADATA_INDEX];
    if (info) {
        for (int i = 0; i < info->count; i++) {
            kv_t *kv = (kv_t*) info->list[i];
            if (kv) {
                free(kv->key);
                free(kv->value);
                free(kv);
            }
        }
        free(info->list);
        free(info);
    }

    free(index_map);
}

int kv_fibonacci_hash(const char *key)
{
    if (!key) return -1;

    size_t n = strlen(key);
    if (n < 2) return -1;

    if (n > KV_MAX_KEY_LEN) {
        n = KV_MAX_KEY_LEN;
    }

    /* Pure Fibonacci-weighted multiplicative hash (uint64_t internally).
     *
     * Every character in the key contributes (full string entropy).
     * Each character is weighted by an odd Fibonacci-derived value:
     *   weight_i = 2 * F_i + 1   (always odd; prevents bit-loss on long keys)
     * The combine step is multiplicative (hash = hash * weight + norm),
     * which makes the hash order-sensitive -- "ab" and "ba" no longer collide --
     * while staying entirely within the Fibonacci concept (no djb2).
     *
     * All arithmetic is uint64_t; unsigned overflow is well-defined in C.
     * Fibonacci values are capped at 1,000,000 to keep the range bounded.
     */
    uint64_t hash = 1;
    uint64_t f_prev = 0, f_curr = 1;

    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)key[i];
        uint64_t norm = (uint64_t)kv_normalize_char(c);
        uint64_t weight = (f_curr * 2u) + 1u;  /* odd Fibonacci weight: 1, 3, 5, 9, 15, ... */

        hash = hash * weight + norm;

        uint64_t f_next = f_prev + f_curr;
        f_prev = f_curr;
        f_curr = (f_next > 1000000u) ? (f_next % 1000000u) : f_next;
    }

    /* Map to [1, KV_TABLE_SIZE - 1] so slot 0 (metadata) is never overwritten */
    return 1 + (int)(hash % KV_DATA_SLOTS);
}

int kv_hash(const char *key)
{
    if (!key) return 1;

    size_t len = strlen(key);
    if (len > KV_MAX_KEY_LEN) {
        len = KV_MAX_KEY_LEN;
    }

    unsigned int sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += (unsigned int) kv_normalize_char((unsigned char) key[i]);
    }

    return 1 + (int) (sum % KV_DATA_SLOTS);
}

void kv_set(kv_addr *index_map, const char *key, const char *value)
{
    if (!index_map || !key || !value) return;
    if (key[0] == '\0' || value[0] == '\0') return;

    int start_idx = kv_fibonacci_hash(key);
    if (start_idx < 1) return;

    kv_info_t *info = (kv_info_t*) index_map[KV_METADATA_INDEX];
    if (!info) return;

    /* Probe table starting at start_idx */
    int idx = start_idx;
    for (int probed = 0; probed < KV_DATA_SLOTS; probed++) {
        kv_t *existing = (kv_t*) index_map[idx];
        if (!existing) {
            break;  /* Found empty slot */
        }
        if (existing->key && strcmp(existing->key, key) == 0) {
            /* Key already exists - update value in place */
            size_t val_len = strlen(value);
            char *new_value = (char*) realloc(existing->value, val_len + 1);
            if (new_value) {
                existing->value = new_value;
                strcpy(existing->value, value);
            }
            return;
        }
        idx = kv_next_slot(idx);
    }

    /* Reject insertion if table is completely full */
    if (index_map[idx] != 0) {
        return;
    }

    /* Allocate new entry */
    kv_t *kv = (kv_t*) malloc(sizeof(kv_t));
    if (!kv) return;

    size_t key_len = strlen(key);
    size_t val_len = strlen(value);

    kv->key = (char*) malloc(key_len + 1);
    kv->value = (char*) malloc(val_len + 1);

    if (!kv->key || !kv->value) {
        free(kv->key);
        free(kv->value);
        free(kv);
        return;
    }

    strcpy(kv->key, key);
    strcpy(kv->value, value);

    /* Append to metadata tracking list */
    kv_addr *new_list = (kv_addr*) realloc(info->list,
                                            (size_t)(info->count + 1) * sizeof(kv_addr));
    if (!new_list) {
        free(kv->key);
        free(kv->value);
        free(kv);
        return;
    }

    info->list = new_list;
    info->list[info->count] = (kv_addr) kv;
    info->count++;

    /* Commit to hash table */
    index_map[idx] = (kv_addr) kv;
}

const char* kv_get(const kv_addr *index_map, const char *key)
{
    if (!index_map || !key) return NULL;

    int idx = kv_fibonacci_hash(key);
    if (idx < 1) return NULL;

    for (int probed = 0; probed < KV_DATA_SLOTS; probed++) {
        kv_t *kv = (kv_t*) index_map[idx];
        if (!kv) {
            return NULL;
        }
        if (kv->key && strcmp(kv->key, key) == 0) {
            return kv->value;
        }
        idx = kv_next_slot(idx);
    }

    return NULL;
}

int kv_get_count(const kv_addr *index_map)
{
    if (!index_map) return 0;
    kv_info_t *info = (kv_info_t*) index_map[KV_METADATA_INDEX];
    return info ? info->count : 0;
}

kv_addr* kv_get_list(const kv_addr *index_map)
{
    if (!index_map) return NULL;
    kv_info_t *info = (kv_info_t*) index_map[KV_METADATA_INDEX];
    return info ? info->list : NULL;
}
