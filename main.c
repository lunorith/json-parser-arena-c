#include <stdio.h>
#include <string.h>
#include "arena.h"
#include "json.h"

int main()
{
    Arena a;
    arena_init(&a);

    char input[256];

    printf("Enter JSON: ");
    fgets(input, sizeof(input), stdin);

    input[strcspn(input, "\n")] = 0;

    JsonValue *root = json_parse(&a, input);

    if (!root)
    {
        printf("Parse failed\n");
        return 1;
    }

    printf("Parsed successfully!\nType = %d\n", root->type);

    return 0;
}