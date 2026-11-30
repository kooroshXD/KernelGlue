#include <stdio.h>
#include "glue_runtime.h"

int main()
{
    char first[] = "GLUE";
    char second[] = "GLUE";
    char third[] = "RUNTIME";

    printf("Test 1: %d\n", glue_memcmp(first, second, 4));
    printf("Test 2: %d\n", glue_memcmp(first, third, 4));

    return 0;
}
