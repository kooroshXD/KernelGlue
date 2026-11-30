#ifndef GLUE_STRING_H
#define GLUE_STRING_H

#include <stddef.h>

size_t glue_string_length(const char *str);
int glue_string_compare(const char *str1, const char *str2);
char *glue_string_copy(char *dest, const char *src);
char *glue_string_concat(char *dest, const char *src);

#endif
