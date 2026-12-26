#ifndef MINITMPL_TEMPLATE_H
#define MINITMPL_TEMPLATE_H

#include "strbuf.h"
#include "vars.h"

struct template_ctx {
    const struct vars* vars;
    /** Directory that partials are loaded from */
    const char* dir;
};

/** Render text to out, returns 0 on success. Pass 0 as depth. */
int template_render(const struct template_ctx* ctx, const char* text,
                    struct strbuf* out, int depth);

#endif
