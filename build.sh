#!/bin/bash
# ========================================================================
# Build Script for POSIX C CGI Backend
# Author: Novareza Klifartha <klifartha.reza@gmail.com>
# ========================================================================
# Supports Linux (glibc) and Windows (MSYS2/MinGW64)
# Compiles all components with strict ANSI C99 compliance
# ========================================================================

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

CFLAGS="-Wall -ansi -std=c99 -pedantic -D_FORTIFY_SOURCE=2 -fstack-protector-strong -O2"

UNAME=$(uname -s)
if [[ "$UNAME" == *"MINGW"* ]] || [[ "$UNAME" == *"MSYS"* ]] || [[ "$UNAME" == *"CYGWIN"* ]]; then
    PLATFORM="windows"
    MARIADB_INC="-I/mingw64/include/mariadb -I/mingw64/include/mariadb/mysql"
    MARIADB_LIB="-L/mingw64/lib -lmariadb"
    LDFLAGS=""
    EXE_EXT=".exe"
    SO_EXT=".so"
else
    PLATFORM="linux"
    MARIADB_INC="-I/usr/include/mariadb"
    MARIADB_LIB="-L/usr/lib64/mariadb -lmariadb -lpthread -lm -lrt"
    LDFLAGS="-ldl"
    EXE_EXT=""
    SO_EXT=".so"
fi

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}  Building POSIX C CGI Backend${NC}"
echo -e "${GREEN}  Platform: $PLATFORM${NC}"
echo -e "${GREEN}========================================${NC}"

clean() {
    echo -e "${YELLOW}Cleaning previous builds...${NC}"
    rm -f api${EXE_EXT} user${SO_EXT} db${SO_EXT} db_conf${SO_EXT}
    rm -f test${EXE_EXT} fibo${EXE_EXT} number${EXE_EXT} kv_map_test${EXE_EXT}
    echo -e "${GREEN}Done.${NC}"
}

build_api() {
    echo -e "${YELLOW}Building api${EXE_EXT}...${NC}"
    gcc -o api${EXE_EXT} api.c kv_map.c http_request.c lib_func.c \
        $CFLAGS $LDFLAGS
    echo -e "${GREEN}  -> api${EXE_EXT} built${NC}"
}

build_user() {
    echo -e "${YELLOW}Building user${SO_EXT}...${NC}"
    gcc -o user${SO_EXT} user.c lib_func.c -shared -fPIC $CFLAGS $LDFLAGS
    echo -e "${GREEN}  -> user${SO_EXT} built${NC}"
}

build_db() {
    echo -e "${YELLOW}Building db${SO_EXT}...${NC}"
    gcc -o db${SO_EXT} db.c -shared -fPIC $CFLAGS $MARIADB_INC $MARIADB_LIB
    echo -e "${GREEN}  -> db${SO_EXT} built${NC}"
}

build_db_conf() {
    echo -e "${YELLOW}Building db_conf${SO_EXT}...${NC}"
    gcc -o db_conf${SO_EXT} db_config.c -shared -fPIC $CFLAGS
    echo -e "${GREEN}  -> db_conf${SO_EXT} built${NC}"
}

build_test() {
    echo -e "${YELLOW}Building test${EXE_EXT}...${NC}"
    gcc -o test${EXE_EXT} test.c kv_map.c http_request.c lib_func.c \
        $CFLAGS $LDFLAGS
    echo -e "${GREEN}  -> test${EXE_EXT} built${NC}"
}

build_fibo() {
    echo -e "${YELLOW}Building fibo${EXE_EXT}...${NC}"
    gcc -o fibo${EXE_EXT} fibo.c $CFLAGS
    echo -e "${GREEN}  -> fibo${EXE_EXT} built${NC}"
}

build_number() {
    echo -e "${YELLOW}Building number${EXE_EXT}...${NC}"
    gcc -o number${EXE_EXT} number.c $CFLAGS
    echo -e "${GREEN}  -> number${EXE_EXT} built${NC}"
}

build_kv_map_test() {
    echo -e "${YELLOW}Building kv_map_test${EXE_EXT}...${NC}"
    gcc -o kv_map_test${EXE_EXT} kv_map_test.c kv_map.c $CFLAGS
    echo -e "${GREEN}  -> kv_map_test${EXE_EXT} built${NC}"
}

case "${1:-all}" in
    clean)       clean ;;
    api)         build_api ;;
    user)        build_user ;;
    db)          build_db ;;
    db_conf)     build_db_conf ;;
    test)        build_test ;;
    fibo)        build_fibo ;;
    number)      build_number ;;
    kv_map_test) build_kv_map_test ;;
    all|"")
        clean
        build_api
        build_user
        build_db
        build_db_conf
        build_test
        build_fibo
        build_number
        build_kv_map_test
        echo -e "${GREEN}========================================${NC}"
        echo -e "${GREEN}  All components built successfully!${NC}"
        echo -e "${GREEN}========================================${NC}"
        ;;
    *)
        echo -e "${RED}Unknown target: $1${NC}"
        echo "Usage: $0 [clean|api|user|db|db_conf|test|fibo|number|kv_map_test|all]"
        exit 1
        ;;
esac
