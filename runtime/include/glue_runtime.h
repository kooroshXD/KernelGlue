#ifndef GLUE_RUNTIME_H
#define GLUE_RUNTIME_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void *glue_alloc(size_t size);
void glue_free(void *memory);
void glue_panic(const char *message);
void *glue_realloc(void *memory, size_t new_size);
void *glue_calloc(size_t count, size_t size);
void glue_assert(int condition, const char *message);
void glue_memset(void *memory, int value, size_t size);
int glue_memcmp(const void *memory1, const void *memory2, size_t size);

#endif // GLUE_RUNTIME_H
