/*
 * Call graph with cycles. "needs" is the precondition of a function.
 * Every *_ok function is safe, every *_bad function overflows.
 *
 * Cycles:
 *   local_only       -> local_only                            (self)
 *   copy_after       -> copy_after                            (self)
 *   repeat_ok_simple -> repeat_ok_simple                      (self)
 *   repeat           -> repeat                                (self)
 *   ping             -> pong -> ping                          (2 functions)
 *   emit_value       -> emit_list -> emit_item -> emit_value  (3 functions)
 *
 * Does the worklist stop?
 *   local_only                always, it needs nothing from its caller
 *   repeat_ok_simple          if conditions on n are ignored, or if new
 *                             conditions that are already implied are dropped
 *   copy_after                if conditions on n are ignored. Otherwise each
 *                             iteration adds a new case: n == 0, n == 1, ...
 *   repeat, ping, emit_value  only with a cap, widening or a closed form, the
 *                             precondition grows on every iteration
 *
 * emit_value also calls repeat, so one cycle depends on another.
 */
#include <string.h>

/* needs: strlen(dst) + strlen(src) + 1 <= capacity(dst) */
static void append(char* dst, const char* src)
{
    strcat(dst, src);
}

/* ============================= Cycles ============================= */

/*
 * The only write is to a local buffer and always fits (6 <= 8), so there is
 * nothing to pass around the cycle.
 *
 * needs: nothing
 */
static void local_only(unsigned n)
{
    char buf[8];
    strcpy(buf, "hello");
    if (n == 0) {
        return;
    }
    local_only(n - 1);
}

/*
 * The arguments that matter never change, so the precondition is stable
 * after one iteration, as long as conditions on n are ignored.
 *
 * needs: strlen(src) + 1 <= capacity(dst)
 */
static void copy_after(char* dst, const char* src, unsigned n)
{
    if (n == 0) {
        strcpy(dst, src);
        return;
    }
    copy_after(dst, src, n - 1);
}

/*
 * Like repeat below, but every step overwrites dst instead of appending to it.
 * The recursive call only adds "if n > 1: strlen(src) + 1 <= capacity(dst)",
 * which is already implied, so the worklist stops.
 *
 * needs: strlen(src) + 1 <= capacity(dst), if n > 0
 */
static void repeat_ok_simple(char* dst, const char* src, unsigned n)
{
    if (n == 0) {
        return;
    }
    strcpy(dst, src);
    repeat_ok_simple(dst, src, n - 1);
}

/*
 * The precondition grows on every iteration, so a naive worklist never
 * reaches a fixed point. Same for the two cycles below.
 *
 * needs: strlen(dst) + n * strlen(src) + 1 <= capacity(dst)
 */
static void repeat(char* dst, const char* src, unsigned n)
{
    if (n == 0) {
        return;
    }
    append(dst, src);
    repeat(dst, src, n - 1);
}

static void pong(char* dst, unsigned n);

/* needs: strlen(dst) + 4 * n + 1 <= capacity(dst), if n > 0 */
static void ping(char* dst, unsigned n)
{
    if (n == 0) {
        return;
    }
    append(dst, "ping");
    pong(dst, n - 1);
}

/* needs: same as ping */
static void pong(char* dst, unsigned n)
{
    if (n == 0) {
        return;
    }
    append(dst, "pong");
    ping(dst, n - 1);
}

static void emit_list(char* dst, unsigned depth);

/*
 * Writes "x" wrapped in depth pairs of brackets, e.g. "[[x]]".
 *
 * needs: strlen(dst) + 2 * depth + 2 <= capacity(dst)
 */
static void emit_value(char* dst, unsigned depth)
{
    if (depth == 0) {
        repeat(dst, "x", 1);
        return;
    }
    emit_list(dst, depth);
}

/* needs: depth > 0, otherwise same as emit_value */
static void emit_item(char* dst, unsigned depth)
{
    emit_value(dst, depth - 1);
}

/* needs: depth > 0, otherwise same as emit_value */
static void emit_list(char* dst, unsigned depth)
{
    append(dst, "[");
    emit_item(dst, depth);
    append(dst, "]");
}

/* ============================= Callers ============================ */

static void copy_after_ok(void)
{
    char buf[8];
    copy_after(buf, "1234567", 3); /* 8 bytes */
}

static void copy_after_bad(void)
{
    char buf[8];
    copy_after(buf, "12345678", 3); /* BUG: 9 bytes */
}

static void repeat_ok(void)
{
    char buf[16] = "";
    repeat(buf, "abc", 5); /* 16 bytes */
}

static void repeat_bad(void)
{
    char buf[16] = "";
    repeat(buf, "abc", 6); /* BUG: 19 bytes */
}

static void ping_ok(void)
{
    char buf[16] = "";
    ping(buf, 3); /* 13 bytes */
}

static void ping_bad(void)
{
    char buf[16] = "";
    ping(buf, 4); /* BUG: 17 bytes */
}

static void emit_ok(void)
{
    char buf[8] = "";
    emit_value(buf, 3); /* 8 bytes */
}

static void emit_bad(void)
{
    char buf[8] = "";
    emit_value(buf, 4); /* BUG: 10 bytes */
}

/* ============================= Drivers ============================ */

static void run_self(void)
{
    char buf[4];
    local_only(3);
    copy_after_ok();
    copy_after_bad();
    repeat_ok_simple(buf, "abc", 5); /* 4 bytes, no matter what n is */
    repeat_ok();
    repeat_bad();
}

static void run_mutual(void)
{
    ping_ok();
    ping_bad();
    emit_ok();
    emit_bad();
}

int main(void)
{
    run_self();
    run_mutual();
    return 0;
}
