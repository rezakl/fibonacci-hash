/**
 * @file number.c
 * @brief Dynamic Memory Allocation Demo
 *
 * Educational example demonstrating proper malloc/free usage,
 * bounds checking, and memory safety practices in C.
 *
 * Build: gcc -o number number.c -Wall -ansi -std=c99 -pedantic -D_FORTIFY_SOURCE=2 -fstack-protector-strong -O2
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include <stdio.h>
#include <stdlib.h>

#define ARRAY_SIZE 10

/**
 * @brief Demonstrate safe dynamic memory allocation and bounds checking
 */
int main(void)
{
    printf("=== Dynamic Memory Allocation Demo ===\n\n");

    int *ptr = (int*) malloc(ARRAY_SIZE * sizeof(int));
    if (ptr == NULL) {
        fprintf(stderr, "ERROR: Memory allocation failed\n");
        return 1;
    }

    printf("Memory successfully allocated (%d integers)\n", ARRAY_SIZE);

    for (int i = 0; i < ARRAY_SIZE; i++) {
        ptr[i] = i + 1;
    }

    printf("Array contents: ");
    for (int i = 0; i < ARRAY_SIZE; i++) {
        printf("%d ", ptr[i]);
    }
    printf("\n");

    /* Bounds-checked access demonstration */
    int test_index = ARRAY_SIZE + 5;
    printf("\nChecking out-of-bounds access (index %d)...\n", test_index);
    if (test_index >= 0 && test_index < ARRAY_SIZE) {
        printf("Value at index %d: %d\n", test_index, ptr[test_index]);
    } else {
        printf("Index %d out of bounds [0, %d) - access prevented\n",
               test_index, ARRAY_SIZE);
    }

    free(ptr);
    ptr = NULL;

    printf("\nMemory freed successfully\n");
    return 0;
}
