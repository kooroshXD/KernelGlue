#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdio.h>
#include <stdarg.h>

void terminal_log(const char *format, ...);
void terminal_get(const char *format, ...);

#endif // TERMINAL_H
