#ifndef MINITMPL_UTIL_H
#define MINITMPL_UTIL_H

#include <stddef.h>

/** malloc that exits on failure */
void* xmalloc(size_t size);

/** Heap copy of s */
char* str_dup(const char* s);

/** Trim whitespace in place, returns the new start */
char* str_trim(char* s);

/** Read a whole file into a heap string, NULL on failure */
char* read_file(const char* path);

/** Heap copy of the directory part of path ("." if there is none) */
char* path_dir(const char* path);

/** Write "dir/name" to dst, which must be large enough */
void path_join(char* dst, const char* dir, const char* name);

#endif
