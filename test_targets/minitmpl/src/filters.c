#include "filters.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "util.h"

#define FILTER_NAME_MAX 16

static void lower_in_place(char* s)
{
    for (; *s; s++) {
        *s = (char)tolower((unsigned char)*s);
    }
}

static char* filter_upper(const char* value)
{
    char* out = str_dup(value);
    for (char* p = out; *p; p++) {
        *p = (char)toupper((unsigned char)*p);
    }
    return out;
}

static char* filter_lower(const char* value)
{
    char* out = str_dup(value);
    lower_in_place(out);
    return out;
}

static char* filter_quote(const char* value)
{
    char* out = xmalloc(strlen(value) + 2);
    sprintf(out, "\"%s\"", value);
    return out;
}

char* filters_apply(const char* name, const char* value)
{
    char id[FILTER_NAME_MAX];
    strcpy(id, name);
    lower_in_place(id);

    if (strcmp(id, "upper") == 0) {
        return filter_upper(value);
    }
    if (strcmp(id, "lower") == 0) {
        return filter_lower(value);
    }
    if (strcmp(id, "quote") == 0) {
        return filter_quote(value);
    }
    return NULL;
}
