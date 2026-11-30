#include "glue_runtime.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void *glue_alloc(size_t size)
{
    char *memory_holder;
    printf("Requested memory size: %zu bytes\n", size);
    memory_holder = (char *) malloc(size);
    if(memory_holder == NULL){
        glue_panic("we cant alloc the memory");
    }

    return memory_holder;
}

void glue_free(void *memory)
{
    free(memory);
}

void glue_panic(const char *message)
{
    fprintf(stderr, "GLUE Runtime Error: %s\n", message);
    exit(EXIT_FAILURE);
}

void *glue_realloc(void *memory , size_t new_size)
{
    void *new_memory = realloc(memory , new_size);
    if(new_memory == NULL){
        glue_panic("we cant realloc the memory");
    }

    return new_memory;
}

void *glue_calloc(size_t count , size_t size)
{
    void *new_memory = calloc(count , size);
    if(new_memory == NULL){
        glue_panic("we cant alloc the memory");
    }

    return new_memory;
}

void glue_assert(int condiion , const char *message)
{
    if(condiion == 0){
        glue_panic(message);
    }
}

void glue_memset(void *memory, int value, size_t size)
{
    memset(memory, value, size);
}

int glue_memcmp(const void *memory1, const void *memory2, size_t size)
{
    return memcmp(memory1, memory2, size);
}
