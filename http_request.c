/**
 * @file http_request.c
 * @brief HTTP Request Parser Implementation
 *
 * Parses CGI environment variables and stdin to extract HTTP request parameters.
 * Supports:
 * - GET: QUERY_STRING environment variable
 * - POST application/x-www-form-urlencoded: stdin body
 * - POST multipart/form-data: stdin body with boundary parsing
 *
 * Memory Management:
 * - Uses kv_map for parameter storage (caller owns the map)
 * - Temporary allocations for token parsing are freed before return
 *
 * Security Notes:
 * - Bounded buffer copies prevent buffer overflows
 * - No shell command execution
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#include "http_request.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ========================================================================
 * Constants
 * ======================================================================== */

#define HTTP_MAX_TOKENS       1024     /**< Max key-value pairs in request */
#define HTTP_MAX_PAIR_LEN     128      /**< Max length of key=value pair */
#define HTTP_MAX_KEY_LEN      32       /**< Max key length */
#define HTTP_MAX_VALUE_LEN    96       /**< Max value length */
#define HTTP_STDIN_BUF_SIZE   255      /**< Stdin read buffer size */
#define HTTP_MULTIPART_PREFIX "------" /**< Multipart boundary prefix */

/* ========================================================================
 * Internal Helper Functions
 * ======================================================================== */

/**
 * @brief Split string by delimiter into dynamically allocated array
 *
 * @param[out] result Pre-allocated array of char* (caller must free each)
 * @param str Input string to split (copied to bounded local buffer)
 * @param delimiter Single-character delimiter
 * @return Number of tokens found, or -1 on allocation failure
 * @note Result array must have at least HTTP_MAX_TOKENS elements
 */
static int str_explode(char **result, const char *str, char delimiter)
{
    if (!result || !str) return -1;

    char buf[1024];
    strncpy(buf, str, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char delim[2] = { delimiter, '\0' };
    int count = 0;
    char *token = strtok(buf, delim);

    while (token && count < HTTP_MAX_TOKENS) {
        result[count] = (char*) malloc(HTTP_MAX_PAIR_LEN);
        if (!result[count]) {
            for (int i = 0; i < count; i++) {
                free(result[i]);
            }
            return -1;
        }
        strncpy(result[count], token, HTTP_MAX_PAIR_LEN - 1);
        result[count][HTTP_MAX_PAIR_LEN - 1] = '\0';
        count++;
        token = strtok(NULL, delim);
    }
    return count;
}

/* ========================================================================
 * Public API Implementation
 * ======================================================================== */

int http_parse_query_string(kv_addr *index_map, const char *query_string)
{
    if (!index_map || !query_string) return -1;

    char **tokens = (char**) malloc(HTTP_MAX_TOKENS * sizeof(char*));
    if (!tokens) return -1;

    int pair_count = str_explode(tokens, query_string, '&');
    if (pair_count < 0) {
        free(tokens);
        return -1;
    }

    for (int i = 0; i < pair_count; i++) {
        char *pair = tokens[i];
        char *eq_pos = strchr(pair, '=');

        char key[HTTP_MAX_KEY_LEN];
        char value[HTTP_MAX_VALUE_LEN];
        key[0] = '\0';
        value[0] = '\0';

        if (eq_pos) {
            size_t key_len = (size_t) (eq_pos - pair);
            if (key_len >= HTTP_MAX_KEY_LEN) {
                key_len = HTTP_MAX_KEY_LEN - 1;
            }
            memcpy(key, pair, key_len);
            key[key_len] = '\0';

            const char *val_start = eq_pos + 1;
            size_t val_len = strlen(val_start);
            if (val_len >= HTTP_MAX_VALUE_LEN) {
                val_len = HTTP_MAX_VALUE_LEN - 1;
            }
            memcpy(value, val_start, val_len);
            value[val_len] = '\0';
        } else {
            strncpy(key, pair, HTTP_MAX_KEY_LEN - 1);
            key[HTTP_MAX_KEY_LEN - 1] = '\0';
        }

        kv_set(index_map, key, value);
    }

    for (int i = 0; i < pair_count; i++) {
        free(tokens[i]);
    }
    free(tokens);

    return 0;
}

int http_parse_request(kv_addr *index_map)
{
    if (!index_map) return -1;

    const char *request_method = getenv("REQUEST_METHOD");
    const char *content_type   = getenv("CONTENT_TYPE");
    const char *query_string   = getenv("QUERY_STRING");

    if (!request_method || !content_type) {
        return 0;
    }

    /* HTTP GET */
    if (strcmp(request_method, "GET") == 0) {
        if (query_string && query_string[0] != '\0') {
            return http_parse_query_string(index_map, query_string);
        }
        return 0;
    }

    /* Only POST handled below */
    if (strcmp(request_method, "POST") != 0) {
        return 0;
    }

    /* POST: application/x-www-form-urlencoded */
    if (strcmp(content_type, "application/x-www-form-urlencoded") == 0) {
        char buffer[HTTP_STDIN_BUF_SIZE];
        memset(buffer, 0, sizeof(buffer));

        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return -1;
        }

        if (strncmp(buffer, HTTP_MULTIPART_PREFIX, strlen(HTTP_MULTIPART_PREFIX)) != 0) {
            return http_parse_query_string(index_map, buffer);
        }
        /* Fall through if boundary prefix detected */
    }

    /* POST: multipart/form-data */
    if (strncmp(content_type, "multipart/form-data", 19) == 0 ||
        strcmp(content_type, "application/x-www-form-urlencoded") == 0) {
        char curr[HTTP_STDIN_BUF_SIZE];
        char prev[HTTP_STDIN_BUF_SIZE];
        memset(curr, 0, sizeof(curr));
        memset(prev, 0, sizeof(prev));

        if (fgets(curr, sizeof(curr), stdin) == NULL) {
            return -1;
        }

        if (strncmp(curr, HTTP_MULTIPART_PREFIX, strlen(HTTP_MULTIPART_PREFIX)) != 0) {
            return -2;
        }

        char key[50] = {0};
        char value[255] = {0};
        short expect_value = 0;

        while (fgets(curr, sizeof(curr), stdin) != NULL) {
            if (strcmp(curr, prev) == 0) {
                break;
            }
            strncpy(prev, curr, sizeof(prev) - 1);
            prev[sizeof(prev) - 1] = '\0';

            if (!expect_value && strstr(curr, "Content-Disposition:")) {
                char fmt[80];
                sprintf(fmt, "Content-Disposition: form-data; name=\"%%%lus\"",
                        (unsigned long) (sizeof(key) - 1));
                if (sscanf(curr, fmt, key) == 1) {
                    size_t kl = strlen(key);
                    if (kl > 0 && key[kl - 1] == '"') {
                        key[kl - 1] = '\0';
                    }
                    expect_value = 1;
                }
            } else if (expect_value && (strcmp(curr, "\r\n") == 0 || strcmp(curr, "\n") == 0)) {
                /* Empty line precedes value payload */
            } else if (expect_value && strlen(curr) > 0) {
                strncpy(value, curr, sizeof(value) - 1);
                value[sizeof(value) - 1] = '\0';

                size_t vl = strlen(value);
                if (vl > 0 && value[vl - 1] == '\n') value[--vl] = '\0';
                if (vl > 0 && value[vl - 1] == '\r') value[--vl] = '\0';

                kv_set(index_map, key, value);
                expect_value = 0;
                key[0] = '\0';
                value[0] = '\0';
            }
        }
        return 0;
    }

    /* POST: application/json (placeholder for future extension) */
    if (strcmp(content_type, "application/json") == 0) {
        return 0;
    }

    return 0;
}
