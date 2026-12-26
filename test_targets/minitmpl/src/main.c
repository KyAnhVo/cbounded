#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "strbuf.h"
#include "template.h"
#include "util.h"
#include "vars.h"

#define VARS_FILE "vars.conf"

/** Heap path of the vars file next to the template */
static char* default_vars_path(const char* dir)
{
    char* path = xmalloc(strlen(dir) + strlen(VARS_FILE) + 2);
    path_join(path, dir, VARS_FILE);
    return path;
}

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s TEMPLATE [VARS]\n", argv[0]);
        return 1;
    }

    char* text = read_file(argv[1]);
    if (!text) {
        fprintf(stderr, "error: cannot read %s\n", argv[1]);
        return 1;
    }

    char* dir = path_dir(argv[1]);
    char* vars_path = argc == 3 ? str_dup(argv[2]) : default_vars_path(dir);

    struct vars vars = {0};
    struct strbuf out;
    strbuf_init(&out);
    vars_set(&vars, "generator", "minitmpl 0.1");

    int rc = vars_load(&vars, vars_path);
    if (rc != 0) {
        fprintf(stderr, "error: cannot read %s\n", vars_path);
    }
    else {
        struct template_ctx ctx = {.vars = &vars, .dir = dir};
        rc = template_render(&ctx, text, &out, 0);
    }
    if (rc == 0) {
        fputs(out.data, stdout);
    }

    strbuf_free(&out);
    vars_free(&vars);
    free(vars_path);
    free(dir);
    free(text);
    return rc == 0 ? 0 : 1;
}
