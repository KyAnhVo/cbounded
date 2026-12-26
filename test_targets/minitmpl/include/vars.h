#ifndef MINITMPL_VARS_H
#define MINITMPL_VARS_H

#define KEY_MAX 32

struct var {
    struct var* next;
    char* value;
    char key[KEY_MAX];
};

/** Linked list of variables, newest first */
struct vars {
    struct var* head;
};

void vars_set(struct vars* vars, const char* key, const char* value);

/** NULL if the key is not set */
const char* vars_get(const struct vars* vars, const char* key);

/** Load key=value lines, returns 0 on success */
int vars_load(struct vars* vars, const char* path);

void vars_free(struct vars* vars);

#endif
