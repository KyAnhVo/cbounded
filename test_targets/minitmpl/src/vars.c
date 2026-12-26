#include "vars.h"

#include <stdlib.h>
#include <string.h>

#include "util.h"

void vars_set(struct vars* vars, const char* key, const char* value)
{
    struct var* v = xmalloc(sizeof(*v));
    strcpy(v->key, key);
    v->value = str_dup(value);
    v->next = vars->head;
    vars->head = v;
}

const char* vars_get(const struct vars* vars, const char* key)
{
    for (const struct var* v = vars->head; v; v = v->next) {
        if (strcmp(v->key, key) == 0) {
            return v->value;
        }
    }
    return NULL;
}

int vars_load(struct vars* vars, const char* path)
{
    char* text = read_file(path);
    if (!text) {
        return -1;
    }

    for (char* line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
        char* eq = strchr(line, '=');
        if (line[0] == '#' || !eq) {
            continue;
        }
        *eq = '\0';
        vars_set(vars, str_trim(line), str_trim(eq + 1));
    }

    free(text);
    return 0;
}

void vars_free(struct vars* vars)
{
    struct var* v = vars->head;
    while (v) {
        struct var* next = v->next;
        free(v->value);
        free(v);
        v = next;
    }
    vars->head = NULL;
}
