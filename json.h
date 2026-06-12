#ifndef JSON_H
#define JSON_H
#include "arena.h"

#include <stddef.h>

typedef struct JsonArray JsonArray;
typedef struct JsonObject JsonObject;

typedef enum {
    JSON_STRING,
    JSON_NUMBER,
    JSON_BOOL,
    JSON_NULL,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue {
    JsonType type;

    union {
        char *string;
        double number;
        int boolean;
        JsonArray *array;
        JsonObject *object;
    };
} JsonValue;

JsonValue *json_parse(struct Arena *arena, const char *text);

#endif