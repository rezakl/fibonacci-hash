/**
 * @file lib_func.c
 * @brief Dynamic Shared Library Loader Implementation
 *
 * Cross-platform dynamic library loading:
 * - POSIX (Linux, macOS, *BSD): dlopen, dlsym, dlclose
 * - Windows / MinGW: LoadLibraryA, GetProcAddress, FreeLibrary
 *
 * Function Signature Convention:
 * Loaded functions are expected to follow: char* func_name(const char* param)
 * Return value: heap-allocated string (freed via lib_func_free) or NULL.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include "lib_func.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ========================================================================
 * Platform-Specific Includes and Macros
 * ======================================================================== */

#if defined(_WIN32) || defined(__CYGWIN__) || defined(__MINGW32__)
    #include <windows.h>
    #define LIB_HANDLE            HMODULE
    #define LIB_OPEN(path)        LoadLibraryA(path)
    #define LIB_SYM(handle, name) ((void*) GetProcAddress(handle, name))
    #define LIB_CLOSE(handle)     FreeLibrary(handle)
    #define LIB_ERROR()           "Windows LoadLibrary/GetProcAddress error"
#else
    #include <dlfcn.h>
    #include <unistd.h>
    #define LIB_HANDLE            void*
    #define LIB_OPEN(path)        dlopen(path, RTLD_LAZY)
    #define LIB_SYM(handle, name) dlsym(handle, name)
    #define LIB_CLOSE(handle)     dlclose(handle)
    #define LIB_ERROR()           dlerror()
#endif

/* ========================================================================
 * Public API Implementation
 * ======================================================================== */

int lib_func(const char *filename, const char *function_name, char **result, const char *param)
{
    if (!filename || !function_name || !result) {
        return -1;
    }

#if !defined(_WIN32) && !defined(__CYGWIN__) && !defined(__MINGW32__)
    if (access(filename, F_OK) != 0) {
        fprintf(stderr, "lib_func: Library not found: %s\n", filename);
        return -1;
    }
#endif

    LIB_HANDLE handle = LIB_OPEN(filename);
    if (!handle) {
        fprintf(stderr, "lib_func: Failed to load library '%s': %s\n", filename, LIB_ERROR());
        return -2;
    }

    /* Use memcpy to convert void* symbol to function pointer cleanly under -pedantic */
    void *sym = LIB_SYM(handle, function_name);
    if (!sym) {
        fprintf(stderr, "lib_func: Symbol not found '%s': %s\n", function_name, LIB_ERROR());
        LIB_CLOSE(handle);
        return -3;
    }

    lib_func_ptr func = NULL;
    memcpy(&func, &sym, sizeof(func));

    char *ret = func(param ? param : "");
    if (!ret) {
        fprintf(stderr, "lib_func: Function '%s' returned NULL\n", function_name);
        LIB_CLOSE(handle);
        return -4;
    }

    *result = ret;
    LIB_CLOSE(handle);
    return 0;
}

void lib_func_free(char *str)
{
    if (str) {
        free(str);
    }
}
