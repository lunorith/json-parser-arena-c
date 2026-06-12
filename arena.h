#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

#define ARENA_SIZE 4096

typedef struct Arena {
    char buffer[ARENA_SIZE];
    size_t offset;
} Arena;

void arena_init(Arena *a);
void *arena_alloc(Arena *a, size_t size);
char *arena_push_string(Arena *a, const char *src);
void arena_reset(Arena *a);

#endif