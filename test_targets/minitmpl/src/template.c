#include "template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filters.h"
#include "util.h"

#define TAG_MAX 64
#define PATH_LEN 128
#define MAX_DEPTH 8

static void report_missing(const char* name)
{
    char msg[64];
    sprintf(msg, "warning: unknown variable '%s'", name);
    fprintf(stderr, "%s\n", msg);
}

/** {{> name }} */
static int render_partial(const struct template_ctx* ctx, const char* name,
                          struct strbuf* out, int depth)
{
    char path[PATH_LEN];
    path_join(path, ctx->dir, name);

    char* text = read_file(path);
    if (!text) {
        fprintf(stderr, "error: cannot read partial %s\n", path);
        return -1;
    }
    int rc = template_render(ctx, text, out, depth + 1);
    free(text);
    return rc;
}

/** {{ name }} or {{ name | filter }} */
static int render_variable(const struct template_ctx* ctx, char* expr,
                           struct strbuf* out)
{
    char* filter = strchr(expr, '|');
    if (filter) {
        *filter = '\0';
        filter = str_trim(filter + 1);
    }

    const char* name = str_trim(expr);
    const char* value = vars_get(ctx->vars, name);
    if (!value) {
        report_missing(name);
        return 0;
    }
    if (!filter) {
        strbuf_append(out, value);
        return 0;
    }

    char* filtered = filters_apply(filter, value);
    if (!filtered) {
        fprintf(stderr, "error: unknown filter %s\n", filter);
        return -1;
    }
    strbuf_append(out, filtered);
    free(filtered);
    return 0;
}

/** s points just past the opening braces, len excludes the closing ones */
static int render_tag(const struct template_ctx* ctx, const char* s, size_t len,
                      struct strbuf* out, int depth)
{
    char tag[TAG_MAX];
    if (len >= TAG_MAX) {
        fputs("error: tag is too long\n", stderr);
        return -1;
    }
    memcpy(tag, s, len);
    tag[len] = '\0';

    char* expr = str_trim(tag);
    if (expr[0] == '>') {
        return render_partial(ctx, str_trim(expr + 1), out, depth);
    }
    return render_variable(ctx, expr, out);
}

int template_render(const struct template_ctx* ctx, const char* text,
                    struct strbuf* out, int depth)
{
    if (depth > MAX_DEPTH) {
        fputs("error: partials are nested too deeply\n", stderr);
        return -1;
    }

    const char* open;
    while ((open = strstr(text, "{{")) != NULL) {
        strbuf_append_n(out, text, (size_t)(open - text));

        const char* start = open + 2;
        const char* close = strstr(start, "}}");
        if (!close) {
            fputs("error: unclosed tag\n", stderr);
            return -1;
        }
        if (render_tag(ctx, start, (size_t)(close - start), out, depth) != 0) {
            return -1;
        }
        text = close + 2;
    }
    strbuf_append(out, text);
    return 0;
}
