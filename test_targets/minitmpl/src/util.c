#include "util.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void* xmalloc(size_t size)
{
    void* p = malloc(size);
    if (!p) {
        fputs("minitmpl: out of memory\n", stderr);
        exit(1);
    }
    return p;
}

char* str_dup(const char* s)
{
    char* copy = xmalloc(strlen(s) + 1);
    strcpy(copy, s);
    return copy;
}

char* str_trim(char* s)
{
    while (isspace((unsigned char)*s)) {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        len--;
    }
    s[len] = '\0';
    return s;
}

char* read_file(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }

    long size = -1;
    if (fseek(f, 0, SEEK_END) == 0) {
        size = ftell(f);
    }
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }

    char* text = xmalloc((size_t)size + 1);
    size_t n = fread(text, 1, (size_t)size, f);
    text[n] = '\0';
    fclose(f);
    return text;
}

char* path_dir(const char* path)
{
    const char* slash = strrchr(path, '/');
    if (!slash) {
        return str_dup(".");
    }
    char* dir = str_dup(path);
    /* Keep the slash itself for files directly under "/" */
    dir[slash == path ? 1 : slash - path] = '\0';
    return dir;
}

void path_join(char* dst, const char* dir, const char* name)
{
    strcpy(dst, dir);
    strcat(dst, "/");
    strcat(dst, name);
}
