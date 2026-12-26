#ifndef MINITMPL_STRBUF_H
#define MINITMPL_STRBUF_H

#include <stddef.h>

/** Growable string, data is always NUL-terminated */
struct strbuf {
    char* data;
    size_t len;
    size_t cap;
};

void strbuf_init(struct strbuf* sb);
void strbuf_free(struct strbuf* sb);
void strbuf_append(struct strbuf* sb, const char* s);
void strbuf_append_n(struct strbuf* sb, const char* s, size_t n);

#endif
