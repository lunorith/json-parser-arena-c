 /* a big block of memory and a pointer that moves forward*/
#include "arena.h"
#include <string.h>

void arena_init(Arena *a)
{
    a->offset = 0;
}

void *arena_alloc(Arena *a, size_t size)
{
    if (a->offset + size > ARENA_SIZE)
        return NULL;

    void *ptr = a->buffer + a->offset;
    a->offset += size;
    return ptr;
}

char *arena_push_string(Arena *a, const char *src)
{
    size_t len = strlen(src) + 1;

    char *dst = arena_alloc(a, len);
    if (!dst) return NULL;

    memcpy(dst, src, len);
    return dst;
}

void arena_reset(Arena *a)
{
    a->offset = 0;
}