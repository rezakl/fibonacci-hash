/**
 * @file http_request.h
 * @brief HTTP Request Parser for CGI Environment
 *
 * Parses HTTP request data from CGI environment variables and stdin.
 * Supports GET query strings and POST form data (application/x-www-form-urlencoded
 * and multipart/form-data), storing parsed parameters in a kv_map.
 *
 * @author Novareza Klifartha <klifartha.reza@gmail.com>
 */

#ifndef HTTP_REQUEST_H
#define HTTP_REQUEST_H

#include "kv_map.h"

/**
 * @brief Parse complete HTTP request from CGI environment
 *
 * Reads REQUEST_METHOD, CONTENT_TYPE, and QUERY_STRING from environment
 * and stdin (for POST body). Dispatches to appropriate parser based
 * on method and content type.
 *
 * @param index_map Initialized kv_map to store parsed parameters
 * @return 0 on success, negative error code on failure
 * @retval  0 Success
 * @retval -1 Invalid input or stdin read error
 * @retval -2 Malformed multipart boundary
 */
int http_parse_request(kv_addr *index_map);

/**
 * @brief Parse application/x-www-form-urlencoded query string
 *
 * Handles both GET query strings and POST body data.
 * Format: key1=value1&key2=value2&...
 * Additional '=' characters within values are preserved.
 *
 * @param index_map Initialized kv_map to store parsed parameters
 * @param query_string Raw query string (from QUERY_STRING env or stdin)
 * @return 0 on success, -1 on error
 */
int http_parse_query_string(kv_addr *index_map, const char *query_string);

#endif /* HTTP_REQUEST_H */
