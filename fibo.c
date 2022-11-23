/**
 * @file fibo.c
 * @brief Fibonacci Sequence Calculation and Hash Demo
 *
 * Standalone utility demonstrating Fibonacci sequence generation
 * and how Fibonacci indices select key characters in kv_map.
 *
 * Build: gcc -o fibo fibo.c -Wall -ansi -std=c99 -pedantic
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define FIBO_TABLE_SIZE 5120
#define FIBO_MAX_KEY    128

#define NORM_CHAR(ch) \
    (((ch) >= '0' && (ch) <= '9') ? (ch) - 47 : \
     ((ch) >= 'A' && (ch) <= 'Z') ? (ch) - 55 : \
     ((ch) == '_')                ? 37        : \
     ((ch) >= 'a' && (ch) <= 'z') ? (ch) - 60 : 0)

/**
 * @brief Print first n Fibonacci numbers
 *
 * F(0) = 0, F(1) = 1
 * F(n) = F(n-1) + F(n-2) for n >= 2
 *
 * @param n Number of Fibonacci terms to print (minimum 2)
 */
void fibonacci_print(int n)
{
    if (n < 2) {
        printf("Need at least 2 numbers\n");
        return;
    }

    int f[FIBO_MAX_KEY + 2];
    if (n > FIBO_MAX_KEY) {
        n = FIBO_MAX_KEY;
    }

    f[0] = 0;
    f[1] = 1;

    printf("f[0] = %d\n", f[0]);
    printf("f[1] = %d\n", f[1]);

    for (int i = 2; i < n; i++) {
        f[i] = f[i - 1] + f[i - 2];
        printf("f[%d] = %d\n", i, f[i]);
    }
}

/**
 * @brief Compute Fibonacci hash for a key string (mirrors kv_fibonacci_hash)
 *
 * @param key Null-terminated key string
 * @return Hash slot in [1, 5119], or -1 if key is NULL or shorter than 2 chars
 */
int fibonacci_hash(const char *key)
{
    if (!key) return -1;

    int n = 0;
    while (key[n] && n < FIBO_MAX_KEY) {
        n++;
    }
    if (n < 2) return -1;

    /* Pure Fibonacci-weighted multiplicative hash (uint64_t internally).
     * Every character contributes, weighted by an odd Fibonacci-derived value:
     *   weight_i = 2 * F_i + 1   (always odd; prevents bit-loss on long keys)
     * Multiplicative combine makes the hash order-sensitive (no commutative collisions)
     * while staying fully within the Fibonacci concept. Unsigned overflow is
     * well-defined in C. Fibonacci values capped at 1,000,000. */
    uint64_t hash = 1;
    uint64_t f_prev = 0, f_curr = 1;

    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)key[i];
        uint64_t norm = (uint64_t)NORM_CHAR(c);
        uint64_t weight = (f_curr * 2u) + 1u;

        hash = hash * weight + norm;

        uint64_t f_next = f_prev + f_curr;
        f_prev = f_curr;
        f_curr = (f_next > 1000000u) ? (f_next % 1000000u) : f_next;
    }

    return 1 + (int)(hash % (FIBO_TABLE_SIZE - 1));
}

int main(void)
{
    printf("=== Fibonacci Sequence Demo ===\n\n");
    fibonacci_print(12);

    printf("\n=== Fibonacci Hash Demo ===\n\n");

    const char *test_keys[] = {
        "name",
        "email",
        "address",
        "phone_number",
        "user_id",
        "session_token",
        "api_key",
        "created_at"
    };

    size_t count = sizeof(test_keys) / sizeof(test_keys[0]);
    for (size_t i = 0; i < count; i++) {
        int hash = fibonacci_hash(test_keys[i]);
        printf("Key: %-20s  Hash: %5d\n", test_keys[i], hash);
    }

    return 0;
}
