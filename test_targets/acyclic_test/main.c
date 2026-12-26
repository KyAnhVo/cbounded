/*
 * Call graph without cycles. "needs" is the precondition of a function.
 * Every *_ok function is safe, every *_bad function overflows.
 *
 * Deepest chain:
 *   main -> run_paths -> path_ok -> make_path -> join -> append -> copy
 *        -> strcpy
 */
#include <stdlib.h>
#include <string.h>

/* ========================= Shared helpers ========================= */

/* needs: strlen(src) + 1 <= capacity(dst) */
static void copy(char* dst, const char* src)
{
    strcpy(dst, src);
}

/* needs: strlen(dst) + strlen(src) + 1 <= capacity(dst) */
static void append(char* dst, const char* src)
{
    copy(dst + strlen(dst), src);
}

/* needs: strlen(a) + strlen(b) + 1 <= capacity(dst) */
static void join(char* dst, const char* a, const char* b)
{
    copy(dst, a);
    append(dst, b);
}

/* needs: strlen(dir) + strlen(file) + 2 <= capacity(dst) */
static void make_path(char* dst, const char* dir, const char* file)
{
    join(dst, dir, "/");
    append(dst, file);
}

/* needs: n <= capacity(dst) */
static void fill(char* dst, size_t n)
{
    memset(dst, '-', n);
}

/* needs: strlen(src) <= n (the example from cbounded's README) */
static char* cpy(const char* src, size_t n)
{
    char* dest = malloc(n + 1);
    copy(dest, src);
    return dest;
}

/* ============================= Callers ============================ */

/* needs: nothing, the size is exact */
static char* path_ok(const char* dir, const char* file)
{
    char* path = malloc(strlen(dir) + strlen(file) + 2);
    make_path(path, dir, file);
    return path;
}

/* BUG for every input: forgets the '/' */
static char* path_bad(const char* dir, const char* file)
{
    char* path = malloc(strlen(dir) + strlen(file) + 1);
    make_path(path, dir, file);
    return path;
}

static void join_ok(void)
{
    char buf[8];
    join(buf, "abc", "defg"); /* 8 bytes */
}

static void join_bad(void)
{
    char buf[8];
    join(buf, "abcd", "efgh"); /* BUG: 9 bytes */
}

static void fill_ok(void)
{
    char buf[16];
    fill(buf, sizeof(buf));
}

static void fill_bad(void)
{
    char buf[16];
    fill(buf, sizeof(buf) + 1); /* BUG: 17 bytes */
}

static void cpy_ok(void)
{
    free(cpy("hello", 5));
}

static void cpy_bad(void)
{
    free(cpy("hello", 4)); /* BUG: 6 bytes into 5 */
}

/* ============================= Drivers ============================ */

static void run_paths(void)
{
    free(path_ok("/usr/lib", "libc.so"));
    free(path_bad("/usr/lib", "libc.so"));
}

static void run_buffers(void)
{
    join_ok();
    join_bad();
    fill_ok();
    fill_bad();
}

static void run_cpy(void)
{
    cpy_ok();
    cpy_bad();
}

int main(void)
{
    run_paths();
    run_buffers();
    run_cpy();
    return 0;
}
