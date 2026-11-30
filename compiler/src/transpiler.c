
#include "transpiler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int transpiler_reserve(struct Transpiler *transpiler, size_t extra)
{
    size_t required = transpiler->length + extra + 1;

    if (required <= transpiler->capacity)
        return 1;

    size_t capacity = transpiler->capacity ? transpiler->capacity : 1024;

    while (capacity < required)
        capacity *= 2;

    char *output = realloc(transpiler->output, capacity);

    if (!output)
        return 0;

    transpiler->output = output;
    transpiler->capacity = capacity;

    return 1;
}

int transpiler_init(struct Transpiler *transpiler)
{
    memset(transpiler, 0, sizeof(*transpiler));

    transpiler->capacity = 1024;
    transpiler->output = malloc(transpiler->capacity);

    if (!transpiler->output)
        return 0;

    transpiler->output[0] = '\0';
    return 1;
}

int transpiler_write(struct Transpiler *transpiler, const char *text)
{
    if (!text)
        return 0;

    size_t length = strlen(text);

    if (!transpiler_reserve(transpiler, length))
        return 0;

    memcpy(transpiler->output + transpiler->length, text, length + 1);
    transpiler->length += length;

    return 1;
}

int transpiler_write_raw(struct Transpiler *transpiler, const char *text)
{
    return transpiler_write(transpiler, text);
}

int transpiler_write_indent(struct Transpiler *transpiler)
{
    for (int i = 0; i < transpiler->indent_level; i++)
    {
        if (!transpiler_write(transpiler, "    "))
            return 0;
    }

    return 1;
}

int transpiler_newline(struct Transpiler *transpiler)
{
    return transpiler_write(transpiler, "\n");
}

void transpiler_close(struct Transpiler *transpiler)
{
    if (transpiler->output)
        free(transpiler->output);

    memset(transpiler, 0, sizeof(*transpiler));
}

int transpiler_write_header(struct Transpiler *transpiler)
{
    if (!transpiler_write(transpiler, "#include <stdio.h>\n"))
        return 0;

    if (transpiler->uses_terminal)
    {
        if (!transpiler_write(transpiler,
            "#include \"../../libraries/terminal/terminal.h\"\n"))
            return 0;
    }

    return transpiler_newline(transpiler);
}

int transpiler_main_start(struct Transpiler *transpiler)
{
    if (!transpiler_write(transpiler, "int main(void)\n{\n"))
        return 0;

    transpiler->indent_level = 1;
    return 1;
}

int transpiler_main_end(struct Transpiler *transpiler)
{
    transpiler->indent_level = 0;

    if (!transpiler_write(transpiler, "}\n\n"))
        return 0;

    return 1;
}

int transpiler_block_end(struct Transpiler *transpiler)
{
    if (transpiler->indent_level > 0)
        transpiler->indent_level--;

    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "}\n"))
        return 0;

    return 1;
}

int transpiler_write_variable(
    struct Transpiler *transpiler,
    const char *type,
    const char *name,
    const char *value)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!strcmp(type, "char") && value && value[0] == '"')
    {
        if (!transpiler_write(transpiler, "char *"))
            return 0;
    }
    else
    {
        if (!transpiler_write(transpiler, type))
            return 0;

        if (!transpiler_write(transpiler, " "))
            return 0;
    }

    if (!transpiler_write(transpiler, name))
        return 0;

    if (!transpiler_write(transpiler, " = "))
        return 0;

    if (!transpiler_write(transpiler, value ? value : "0"))
        return 0;

    if (!transpiler_write(transpiler, ";"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_write_assignment(
    struct Transpiler *transpiler,
    const char *name,
    const char *value)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, name))
        return 0;

    if (!transpiler_write(transpiler, " = "))
        return 0;

    if (!transpiler_write(transpiler, value))
        return 0;

    if (!transpiler_write(transpiler, ";"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_write_return(
    struct Transpiler *transpiler,
    const char *value)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "return "))
        return 0;

    if (!transpiler_write(transpiler, value ? value : "0"))
        return 0;

    if (!transpiler_write(transpiler, ";"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_write_if(
    struct Transpiler *transpiler,
    const char *condition)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "if ("))
        return 0;

    if (!transpiler_write(transpiler, condition))
        return 0;

    if (!transpiler_write(transpiler, ")\n"))
        return 0;

    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "{\n"))
        return 0;

    transpiler->indent_level++;
    return 1;
}

int transpiler_write_else(struct Transpiler *transpiler)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "else\n"))
        return 0;

    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "{\n"))
        return 0;

    transpiler->indent_level++;
    return 1;
}

int transpiler_write_while(
    struct Transpiler *transpiler,
    const char *condition)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "while ("))
        return 0;

    if (!transpiler_write(transpiler, condition))
        return 0;

    if (!transpiler_write(transpiler, ")\n"))
        return 0;

    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "{\n"))
        return 0;

    transpiler->indent_level++;
    return 1;
}

int transpiler_write_for(
    struct Transpiler *transpiler,
    const char *header)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "for ("))
        return 0;

    if (!transpiler_write(transpiler, header))
        return 0;

    if (!transpiler_write(transpiler, ")\n"))
        return 0;

    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "{\n"))
        return 0;

    transpiler->indent_level++;
    return 1;
}

int transpiler_write_terminal_log(
    struct Transpiler *transpiler,
    const char *message)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "printf(\""))
        return 0;

    if (!transpiler_write(transpiler, message))
        return 0;

    if (!transpiler_write(transpiler, "\\n\");"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_write_terminal_log_args(
    struct Transpiler *transpiler,
    const char *arguments)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "printf("))
        return 0;

    if (!transpiler_write(transpiler, arguments))
        return 0;

    if (!transpiler_write(transpiler, ");"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_write_function_result_type(
    struct Transpiler *transpiler,
    const char *name,
    const char *fields)
{
    if (!transpiler_write(transpiler, "typedef struct {\n"))
        return 0;

    if (!transpiler_write(transpiler, fields))
        return 0;

    if (!transpiler_write(transpiler, "} "))
        return 0;

    if (!transpiler_write(transpiler, name))
        return 0;

    if (!transpiler_write(transpiler, "_result;\n\n"))
        return 0;

    return 1;
}

int transpiler_write_function_prototype(
    struct Transpiler *transpiler,
    const char *name,
    const char *parameters,
    const char *result_type)
{
    if (!transpiler_write(transpiler, result_type))
        return 0;

    if (!transpiler_write(transpiler, " "))
        return 0;

    if (!transpiler_write(transpiler, name))
        return 0;

    if (!transpiler_write(transpiler, "("))
        return 0;

    if (parameters && parameters[0])
    {
        if (!transpiler_write(transpiler, parameters))
            return 0;
    }
    else
    {
        if (!transpiler_write(transpiler, "void"))
            return 0;
    }

    if (!transpiler_write(transpiler, ");\n\n"))
        return 0;

    return 1;
}

int transpiler_function_start(
    struct Transpiler *transpiler,
    const char *result_type,
    const char *name,
    const char *parameters)
{
    if (!transpiler_write(transpiler, result_type))
        return 0;

    if (!transpiler_write(transpiler, " "))
        return 0;

    if (!transpiler_write(transpiler, name))
        return 0;

    if (!transpiler_write(transpiler, "("))
        return 0;

    if (parameters && parameters[0])
    {
        if (!transpiler_write(transpiler, parameters))
            return 0;
    }
    else
    {
        if (!transpiler_write(transpiler, "void"))
            return 0;
    }

    if (!transpiler_write(transpiler, ")\n{\n"))
        return 0;

    transpiler->indent_level = 1;
    return 1;
}

int transpiler_function_return_field(
    struct Transpiler *transpiler,
    const char *field,
    const char *value)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "__result."))
        return 0;

    if (!transpiler_write(transpiler, field))
        return 0;

    if (!transpiler_write(transpiler, " = "))
        return 0;

    if (!transpiler_write(transpiler, value))
        return 0;

    if (!transpiler_write(transpiler, ";"))
        return 0;

    return transpiler_newline(transpiler);
}

int transpiler_function_end(struct Transpiler *transpiler)
{
    if (!transpiler_write_indent(transpiler))
        return 0;

    if (!transpiler_write(transpiler, "return __result;\n"))
        return 0;

    if (!transpiler_write(transpiler, "}\n\n"))
        return 0;

    transpiler->indent_level = 0;
    return 1;
}
