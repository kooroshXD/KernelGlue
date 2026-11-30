#include "string.h"
#include <string.h>

size_t glue_string_length(const char *str)
{
    return strlen(str);
}

int glue_string_compare(const char *str1, const char *str2)
{
    return strcmp(str1, str2);
}

char *glue_string_copy(char *dest, const char *src)
{
    return strcpy(dest, src);
}

char *glue_string_concat(char *dest, const char *src)
{
    return strcat(dest, src);
}
