/**
 * @file lib_func.h
 * @brief Dynamic Shared Library Loader
 *
 * Provides a portable interface for loading shared libraries (.so/.dll)
 * and executing exported functions by symbol name at runtime. Uses POSIX
 * dlopen/dlsym on Unix-like systems and LoadLibrary/GetProcAddress on Windows.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#ifndef LIB_FUNC_H
#define LIB_FUNC_H

#include <stddef.h>

/**
 * @brief Function pointer type for loaded library functions
 *
 * Expected signature: char* function_name(const char* param)
 * Returns dynamically allocated string (caller must free) or NULL on error.
 */
typedef char* (*lib_func_ptr)(const char*);

/**
 * @brief Load shared library and execute named function
 *
 * @param filename Path to shared library file (.so on Unix, .dll on Windows)
 * @param function_name Name of exported function to invoke
 * @param[out] result Pointer to receive returned string pointer (caller frees via lib_func_free)
 * @param param Input parameter string passed to function
 * @return 0 on success, negative error code on failure
 * @retval  0 Success
 * @retval -1 Invalid arguments or library file not found
 * @retval -2 Library load failed (dlopen/LoadLibrary)
 * @retval -3 Symbol not found (dlsym/GetProcAddress)
 * @retval -4 Executed function returned NULL
 */
int lib_func(const char *filename, const char *function_name, char **result, const char *param);

/**
 * @brief Free string returned by library function
 *
 * @param str Pointer returned via lib_func's result parameter
 */
void lib_func_free(char *str);

#endif /* LIB_FUNC_H */
