#include <stdio.h>
#include <stdarg.h>
#include "terminal.h"

void terminal_log(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

void terminal_get(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vscanf(format, args);
    va_end(args);
}
