/**
 * @file kv_map.h
 * @brief Custom Key-Value Map with Fibonacci Hashing
 *
 * A lightweight, high-performance key-value store implementation using
 * a custom Fibonacci sequence-based hashing algorithm for key distribution.
 * Designed for CGI environments with strict ANSI C99 compliance.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#ifndef KV_MAP_H
#define KV_MAP_H

#include <stddef.h>
#include <stdint.h>

/* ========================================================================
 * Type Definitions
 * ======================================================================== */

/**
 * @typedef kv_addr
 * @brief Generic address type for storing memory pointers as integers
 *
 * Uses uintptr_t to guarantee pointer-width compatibility across 32-bit
 * and 64-bit platforms.
 */
typedef uintptr_t kv_addr;

/**
 * @struct kv_t
 * @brief Key-Value pair structure
 *
 * Stores dynamically allocated key and value strings.
 * Memory is managed by the kv_map module.
 */
typedef struct kv {
    char *key;      /**< Dynamically allocated key string */
    char *value;    /**< Dynamically allocated value string */
} kv_t;

/**
 * @struct kv_info
 * @brief Internal metadata for tracking stored key-value pairs
 *
 * Maintains a dynamic array of pointers to kv_t structures
 * and a count of active entries.
 */
typedef struct kv_info {
    kv_addr *list;  /**< Dynamic array of kv_t pointers */
    int count;      /**< Number of active key-value pairs */
} kv_info_t;

/* ========================================================================
 * Public API
 * ======================================================================== */

/**
 * @brief Create a new empty key-value map
 *
 * Allocates and initializes the internal data structures.
 * The map uses a fixed-size hash table (5120 slots) with slot 0
 * reserved for metadata (kv_info_t) and slots 1..5119 for entries.
 *
 * @return Pointer to the initialized hash map (kv_addr*), or NULL on failure
 * @note Caller is responsible for calling kv_destroy() to free all memory
 */
kv_addr* kv_new(void);

/**
 * @brief Destroy a key-value map and free all associated memory
 *
 * Iterates through all stored key-value pairs and frees their
 * key strings, value strings, and kv_t structures, then frees
 * the metadata and hash table itself.
 *
 * @param index_map Pointer to the map returned by kv_new()
 */
void kv_destroy(kv_addr *index_map);

/**
 * @brief Compute Fibonacci hash for a given key
 *
 * Uses a pure Fibonacci-weighted multiplicative hash across all key
 * characters (up to KV_MAX_KEY_LEN). Each character contributes with a
 * per-position weight derived from the Fibonacci sequence (F0=0, F1=1,
 * Fn=Fn-1+Fn-2, capped at 1,000,000 via modulo). Weight = 2*F_i + 1
 * (always odd, preventing bit-loss on long keys).
 *
 * Combine step is multiplicative (hash = hash * weight + norm), making
 * the hash order-sensitive (no commutative collisions) and using full
 * string entropy. All arithmetic is uint64_t (unsigned overflow is
 * well-defined in C). Final result maps to slots [1, 5119].
 *
 * @param key Null-terminated key string (max 128 chars processed)
 * @return Hash slot index in [1, 5119], or -1 for invalid/short keys (< 2 chars)
 */
int kv_fibonacci_hash(const char *key);

/**
 * @brief Compute simple additive hash for a given key
 *
 * Sums normalized character values across the entire key.
 * Used as fallback/alternative to Fibonacci hash.
 *
 * @param key Null-terminated key string
 * @return Hash slot index in [1, 5119]
 */
int kv_hash(const char *key);

/**
 * @brief Insert or update a key-value pair in the map
 *
 * If key already exists, updates the value in place.
 * If a hash collision occurs with a different key, uses linear probing
 * across slots [1, 5119] to find the matching key or next free slot.
 *
 * @param index_map Map returned by kv_new()
 * @param key Null-terminated key string (must not be empty)
 * @param value Null-terminated value string (must not be empty)
 * @note Does nothing if key or value is NULL or empty string
 */
void kv_set(kv_addr *index_map, const char *key, const char *value);

/**
 * @brief Retrieve value for a given key
 *
 * @param index_map Map returned by kv_new()
 * @param key Null-terminated key string to look up
 * @return Pointer to value string, or NULL if key not found
 * @note Returned pointer is valid until kv_destroy() or kv_set() updates the key
 */
const char* kv_get(const kv_addr *index_map, const char *key);

/**
 * @brief Get the number of key-value pairs in the map
 *
 * @param index_map Map returned by kv_new()
 * @return Count of active entries
 */
int kv_get_count(const kv_addr *index_map);

/**
 * @brief Get array of all stored kv_t pointers
 *
 * @param index_map Map returned by kv_new()
 * @return Pointer to array of kv_addr (cast to kv_t* for access)
 * @note Array length is given by kv_get_count()
 */
kv_addr* kv_get_list(const kv_addr *index_map);

#endif /* KV_MAP_H */
