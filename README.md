# POSIX C CGI Backend with Fibonacci Hash Map

A high-performance, ANSI C99-compliant CGI backend featuring a custom Fibonacci-sequence-based key-value hash map, modular shared libraries, HTTP request parsing, and MariaDB/MySQL integration.

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                        api (CGI Executable)                     │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐              │
│  │  kv_map     │  │http_request │  │ lib_func    │              │
│  │  (FibHash)  │  │  (Parser)   │  │ (dlopen)    │              │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘              │
└─────────┼────────────────┼────────────────┼──────────────────────┘
          │                │                │
          ▼                ▼                ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Dynamic Shared Libraries                      │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐              │
│  │ user.so     │  │ db.so       │  │ db_conf.so  │              │
│  │ (Business   │  │ (MariaDB    │  │ (Config     │              │
│  │  Logic)     │  │  Queries)   │  │  Credentials)            │
│  └─────────────┘  └─────────────┘  └─────────────┘              │
└─────────────────────────────────────────────────────────────────┘
```

---

## Key Features

### Fibonacci Hash Map (`kv_map`)
- **Algorithm**: Pure Fibonacci-weighted multiplicative hash across all key characters (up to 128 chars), using `F₀=0, F₁=1, Fₙ=Fₙ₋₁+Fₙ₋₂` (capped at 1,000,000 via modulo) with per-position odd weight `2*Fᵢ + 1` and multiplicative combine (`hash = hash * weight + norm`) for order sensitivity and full string entropy. All arithmetic is `uint64_t` (keys `< 2` chars or `NULL` return `-1`)
- **Collision Resolution**: Linear probing across 5119 slots (`1..5119`, with slot `0` reserved for metadata) and exact string comparison
- **Memory Safety**: All allocations tracked via metadata list; complete cleanup via `kv_destroy()`
- **Performance**: O(1) average case, O(n) worst case with full-table scan

### CGI Compliance
- Validates `GATEWAY_INTERFACE` environment variable
- Emits valid `Content-Type` header before response body
- Parses `QUERY_STRING` (GET) and `stdin` (POST)

### HTTP Request Parsing (`http_request`)
- **GET**: Parses `QUERY_STRING` environment variable
- **POST**: Handles `application/x-www-form-urlencoded` and `multipart/form-data`
- **Bounded buffers**: Fixed-size local buffers prevent heap exhaustion
- **Multi-value handling**: Preserves additional `=` in values

### Dynamic Module System (`lib_func`)
- Cross-platform: POSIX `dlopen`/`dlsym` + Windows `LoadLibrary`/`GetProcAddress`
- Function signature convention: `char* func(const char* param)`
- Caller-owned return strings freed via `lib_func_free()`

### Database Integration (`db.so` + `db_conf.so`)
- MariaDB Connector/C (`libmariadb`) for MySQL/MariaDB connectivity
- Credentials isolated in separate `db_conf.so` shared object
- Autocommit enabled; result sets summarized via `mysql_store_result()`

---

## Project Structure

```
fibonacci-hash/
├── README.md
└── backend/
    ├── build.sh              # Unified build script (Linux/MSYS2/MinGW)
    ├── env.txt               # Example CGI environment variables
    │
    ├── api.c                 # Main CGI executable entry point
    ├── api.exe               # (built) CGI binary
    │
    ├── user.c / user.so      # Business logic shared library
    ├── db.c / db.so          # Database operations shared library
    ├── db_config.c / db_conf.so  # DB credentials shared library
    │
    ├── kv_map.h / kv_map.c   # Fibonacci hash map implementation
    ├── kv_list.h             # Legacy compatibility layer (header-only)
    ├── http_request.h / .c   # HTTP request parser
    ├── lib_func.h / .c       # Dynamic library loader
    │
    ├── test.c / test.exe     # Unit test suite
    ├── fibo.c / fibo.exe     # Fibonacci hash demo
    ├── number.c / number.exe # Memory allocation demo
    ├── kv_map_test.c / kv_map_test.exe  # kv_map smoke test
```

---

## Quick Start

### Prerequisites

| Platform | Requirements |
|----------|--------------|
| Linux (Debian/Ubuntu) | `gcc`, `libmariadb-dev`, `make` |
| Linux (Fedora/RHEL) | `gcc`, `mariadb-connector-c-devel` |
| Windows (MSYS2/MinGW64) | `pacman -S gcc mingw-w64-x86_64-libmariadbclient` |

### Build All Components

```bash
cd backend
./build.sh
```

### Individual Targets

```bash
./build.sh api          # Main CGI executable
./build.sh user         # User business logic module
./build.sh db           # Database module (requires MariaDB headers)
./build.sh db_conf      # Database config module
./build.sh test         # Unit test runner
./build.sh fibo         # Fibonacci hash demonstration
./build.sh number       # Memory allocation demo
./build.sh kv_map_test  # kv_map smoke test
./build.sh clean        # Remove all built artifacts
```

---

## CGI Deployment

### Apache / Lighttpd / Nginx (with CGI module)

```apache
# Apache httpd.conf
ScriptAlias /cgi-bin/ "/path/to/fibonacci-hash/backend/"
<Directory "/path/to/fibonacci-hash/backend/">
    Options +ExecCGI
    AddHandler cgi-script .exe
    Require all granted
</Directory>
```

### Environment Setup

```bash
# Required for CGI validation
export GATEWAY_INTERFACE="CGI/1.1"

# Shared library path (for lib_func/dlopen)
export API_LIBRARY_PATH="/path/to/fibonacci-hash/backend"

# Optional: database credentials via environment
# export DB_HOST="localhost"
# export DB_USER="appuser"
# export DB_PASS="secret"
# export DB_NAME="myapp"
```

### Test CGI Execution

```bash
# Simulate GET request
export REQUEST_METHOD="GET"
export QUERY_STRING="name=test&action=demo"
./api

# Simulate POST request
export REQUEST_METHOD="POST"
export CONTENT_TYPE="application/x-www-form-urlencoded"
echo "name=test&action=demo" | ./api
```

---

## API Reference

### kv_map.h

```c
kv_addr* kv_new(void);
void kv_destroy(kv_addr* map);

int kv_fibonacci_hash(const char* key);
int kv_hash(const char* key);

void kv_set(kv_addr* map, const char* key, const char* value);
const char* kv_get(const kv_addr* map, const char* key);

int kv_get_count(const kv_addr* map);
kv_addr* kv_get_list(const kv_addr* map);
```

### http_request.h

```c
int http_parse_request(kv_addr* map);
int http_parse_query_string(kv_addr* map, const char* query_string);
```

### lib_func.h

```c
int lib_func(const char* filename, const char* function_name,
             char** result, const char* param);
void lib_func_free(char* result);
```

### Dynamic Module Interface

All shared libraries export functions matching:

```c
char* function_name(const char* param);  // Returns malloc'd string or NULL
```

---

## Testing

```bash
cd backend
./build.sh test
./test
```

Expected output:
```
========================================
  POSIX C CGI Backend - Test Suite
========================================

--- kv_map Basic Tests ---
  PASS: kv_new returns non-NULL
  PASS: kv_set/kv_get single entry
  ...
--- kv_map Update & Collision Tests ---
  PASS: Update existing key
  PASS: Colliding key stored via probing
  ...
--- http_request Query String Tests ---
  PASS: Parse simple key=value
  PASS: Value with '=' preserved
  ...

========================================
  Test Results: XX passed, 0 failed
========================================
```

---

## Build System Details

### Compiler Flags (CFLAGS)
```
-Wall -ansi -std=c99 -pedantic \
-D_FORTIFY_SOURCE=2 -fstack-protector-strong -O2
```

### Platform-Specific Linking

| Component | Linux | Windows (MSYS2) |
|-----------|-------|-----------------|
| `api` | `-ldl` | (native) |
| `user.so` | `-ldl` | (native) |
| `db.so` | `-lmariadb -lpthread -lm -lrt` | `-lmariadb` |

---

## Security Considerations

- **FORTIFY_SOURCE=2**: Compiler-inserted buffer checks
- **Stack Protector**: Canary-based stack smashing protection
- **Bounded copies**: All string operations use `strncpy`/`memcpy` with explicit sizes
- **Input validation**: CGI environment variables validated before use
- **Credential isolation**: DB passwords kept in separate `db_conf.so`
- **No shell execution**: Zero `system()` or `popen()` calls

---

## Limitations & Future Work

- **Collision handling**: Linear probing only; consider chaining for high-load scenarios
- **Thread safety**: Current design uses global/static state; not thread-safe
- **JSON support**: `application/json` parser stubbed in `http_request.c`
- **Connection pooling**: `db.c` opens/closes connection per query
- **Config format**: `db_conf.so` uses hardcoded defaults; extend to read secure files

---

## License

Educational/Research use. Author: **Novareza Klifartha** <klifartha.reza@gmail.com>

---
