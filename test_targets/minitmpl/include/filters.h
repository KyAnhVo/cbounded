#ifndef MINITMPL_FILTERS_H
#define MINITMPL_FILTERS_H

/**
 * Apply the filter called name (case-insensitive) to value. Returns a heap
 * string, or NULL if there is no such filter.
 */
char* filters_apply(const char* name, const char* value);

#endif
