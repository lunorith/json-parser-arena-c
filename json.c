/*string -> JSON_STRING
number
object
array
true/false (boolean)
null*/
#include "json.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    const char *cur; /*pointing to string*/
    Arena *arena;
} Parser;

/*structures */

struct JsonArray {
    JsonValue **items;
    size_t count;
    size_t capacity;
};

struct JsonObject {
    char **keys;
    JsonValue **values;
    size_t count;
    size_t capacity;
};


/*move the parser pointer forward and skips whitespaces*/
static void skip_ws(Parser *p)
{
    while (*p->cur == ' ' || *p->cur == '\n' ||
           *p->cur == '\t' || *p->cur == '\r')
        p->cur++;
}

/*allocates memory of jsonvalue*/
static JsonValue *new_value(Parser *p)
{
    return arena_alloc(p->arena, sizeof(JsonValue));
}

/* realloc */
/*allocating new memory in the arena then copies old data*/
static void *arena_grow(Parser *p, void *old, size_t old_sz, size_t new_sz)
{
    void *mem = arena_alloc(p->arena, new_sz); /*request a bigger chunk*/
    if (!mem) 
       return NULL; /*if fails*/
   
    if (old)
        memcpy(mem, old, old_sz); /*copies prv data*/

    return mem;
}


/* parsing*/

static JsonValue *parse_value(Parser *p);


/*FOR STRING*/
static JsonValue *parse_string(Parser *p)
{
    if (*p->cur != '"')
        return NULL;

    p->cur++; // skip opening quote
    const char *start = p->cur;

    while (*p->cur && *p->cur != '"') {
        if (*p->cur == '\n') {
            // invalid JSON string
            return NULL;
        }
        p->cur++;
    }

    if (*p->cur != '"') {
        return NULL; // missing closing quote
    }

    size_t len = p->cur - start;

    JsonValue *v = new_value(p);
    if(!v)
         return NULL;
    v->type = JSON_STRING;

    v->string = arena_alloc(p->arena, len + 1);
    if (!v ->string)
         return NULL;
    memcpy(v->string, start, len);
    v->string[len] = '\0';

    p->cur++; // consume closing quote
    return v;
}

/*FOR NUMBER*/
static JsonValue *parse_number(Parser *p)
{
    const char *start = p->cur;

    if (*p->cur == '-') p->cur++; /*handling -ve no.*/
    if (!isdigit((unsigned char)*p->cur))
      return NULL;

    while (isdigit((unsigned char)*p->cur)) p->cur++; /*integer*/

    if (*p->cur == '.')
   {
        p->cur++;

        if (!isdigit((unsigned char)*p->cur))
            return NULL;

        while (isdigit((unsigned char)*p->cur))
            p->cur++;
    }     

    char buf[64];          /*converting substring to no.*/
    size_t len = p->cur - start;

    if (len >= sizeof(buf)) return NULL;

    memcpy(buf, start, len);   /*copy into buffer*/
    buf[len] = '\0';

    JsonValue *v = new_value(p);
    if(!v)
         return NULL;
    v->type = JSON_NUMBER;
    v->number = atof(buf);

    return v;
}

/*FOR BOOL*/
static JsonValue *parse_true(Parser *p)
{
    if (strncmp(p->cur, "true", 4) != 0)
        return NULL;

    p->cur += 4;

    if (isalnum((unsigned char)*p->cur) || *p->cur == '_')
        return NULL;

    JsonValue *v = new_value(p);
    if(!v)
         return NULL;
    v->type = JSON_BOOL;
    v->boolean = 1;

    return v;
}

static JsonValue *parse_false(Parser *p)
{
    if (strncmp(p->cur, "false", 5) != 0)
        return NULL;

    p->cur += 5;

    if (isalnum(*p->cur) || *p->cur == '_')
        return NULL;

    JsonValue *v = new_value(p);
    if(!v)
       return NULL;
    v->type = JSON_BOOL;
    v->boolean = 0;

    return v;
}

static JsonValue *parse_null(Parser *p)
{
    if (strncmp(p->cur, "null", 4) != 0)
        return NULL;

    p->cur += 4;

    if (isalnum(*p->cur) || *p->cur == '_')
        return NULL;

    JsonValue *v = new_value(p);

    if(!v)
         return NULL;
    v->type = JSON_NULL;

    return v;
}



/*FOR ARRAY*/
static JsonValue *parse_array(Parser *p)
{
    p->cur++; // skip '['

    JsonArray *arr = arena_alloc(p->arena, sizeof(JsonArray));
    if (!arr) return NULL;

    arr->count = 0;
    arr->capacity = 4;

    arr->items = arena_alloc(p->arena, sizeof(JsonValue*) * arr->capacity);
    if (!arr->items) return NULL;

    skip_ws(p);

    // empty array
    if (*p->cur == ']') {
        p->cur++;
        goto done;
    }

    while (*p->cur)
    {
        if (arr->count >= arr->capacity)
        {
            size_t old = arr->capacity;
            size_t new_cap = old * 2;

            JsonValue **new_items = arena_grow(
                p,
                arr->items,
                old * sizeof(JsonValue*),
                new_cap * sizeof(JsonValue*)
            );

            if (!new_items) return NULL;

            arr->items = new_items;
            arr->capacity = new_cap;
        }

        skip_ws(p);

        JsonValue *val = parse_value(p);
        if (!val) return NULL;

        arr->items[arr->count++] = val;

        skip_ws(p);

        if (*p->cur == ',') {
            p->cur++;
            skip_ws(p);

            // trailing comma case: [1,]
            if (*p->cur == ']')
                return NULL;

            continue;
        }

        break;
    }

    skip_ws(p);

    if (*p->cur != ']')
        return NULL;

    p->cur++;

done:
    JsonValue *v = new_value(p);
    if (!v) return NULL;

    v->type = JSON_ARRAY;
    v->array = arr;

    return v;
}

/*FOR OBJECT*/

static JsonValue *parse_object(Parser *p)
{
    p->cur++; // skip '{'

    JsonObject *obj = arena_alloc(p->arena, sizeof(JsonObject));
    if (!obj) return NULL;

    obj->count = 0;
    obj->capacity = 4;

    obj->keys = arena_alloc(p->arena, sizeof(char*) * obj->capacity);
    obj->values = arena_alloc(p->arena, sizeof(JsonValue*) * obj->capacity);

    if (!obj->keys || !obj->values) return NULL;

    skip_ws(p);

    if (*p->cur == '}') {
        p->cur++;
        goto done;
    }

    while (*p->cur)
    {
        skip_ws(p);

        JsonValue *key = parse_string(p);
        if (!key) return NULL;

        skip_ws(p);

        if (*p->cur != ':')
            return NULL;

        p->cur++; // consume ':'
        skip_ws(p);

        JsonValue *val = parse_value(p);
        if (!val) return NULL;

        if (obj->count >= obj->capacity)
        {
            size_t old = obj->capacity;
            size_t new_cap = old * 2;

            obj->keys = arena_grow(
                p,
                obj->keys,
                old * sizeof(char*),
                new_cap * sizeof(char*)
            );

            obj->values = arena_grow(
                p,
                obj->values,
                old * sizeof(JsonValue*),
                new_cap * sizeof(JsonValue*)
            );

            if (!obj->keys || !obj->values) return NULL;

            obj->capacity = new_cap;
        }

        obj->keys[obj->count] = key->string;
        obj->values[obj->count] = val;
        obj->count++;

        skip_ws(p);

        if (*p->cur == ',') {
            p->cur++;
            skip_ws(p);

            if (*p->cur == '}')
                return NULL; 

            continue;
        }

        break;
    }

    skip_ws(p);

    if (*p->cur != '}')
        return NULL;

    p->cur++;

done:
    JsonValue *v = new_value(p);
    if (!v) return NULL;

    v->type = JSON_OBJECT;
    v->object = obj;

    return v;
}

/*parse_Value is the dispatcher*/
/*look at current char and decides what json type is*/
/*cur -> cursor moving through text*/

static JsonValue *parse_value(Parser *p)
{
    skip_ws(p);

    switch (*p->cur)
    {
        case '{': return parse_object(p);
        case '[': return parse_array(p);
        case '"': return parse_string(p);
        case 't': return parse_true(p);
        case 'f': return parse_false(p);
        case 'n': return parse_null(p);
        default:
            if (isdigit(*p->cur) || *p->cur == '-')
                return parse_number(p);
            return NULL;
    }
}



JsonValue *json_parse(Arena *arena, const char *text)
{
    Parser p = {
        .cur = text,
        .arena = arena
    };

    JsonValue *root = parse_value(&p);

    skip_ws(&p);

    if (*p.cur != '\0')
        return NULL;

    return root;
}
