#include "strbuf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define INITIAL_CAP 64

/** Make room for extra more characters plus the terminator */
static void strbuf_reserve(struct strbuf* sb, size_t extra)
{
    size_t need = sb->len + extra + 1;
    if (need <= sb->cap) {
        return;
    }

    size_t cap = sb->cap;
    while (cap < need) {
        cap *= 2;
    }
    char* data = realloc(sb->data, cap);
    if (!data) {
        fputs("minitmpl: out of memory\n", stderr);
        exit(1);
    }
    sb->data = data;
    sb->cap = cap;
}

void strbuf_init(struct strbuf* sb)
{
    sb->data = xmalloc(INITIAL_CAP);
    sb->data[0] = '\0';
    sb->len = 0;
    sb->cap = INITIAL_CAP;
}

void strbuf_free(struct strbuf* sb)
{
    free(sb->data);
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
}

void strbuf_append(struct strbuf* sb, const char* s)
{
    size_t n = strlen(s);
    strbuf_reserve(sb, n);
    strcpy(sb->data + sb->len, s);
    sb->len += n;
}

void strbuf_append_n(struct strbuf* sb, const char* s, size_t n)
{
    strbuf_reserve(sb, n);
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}
