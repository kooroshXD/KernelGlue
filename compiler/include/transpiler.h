
#ifndef TRANSPILER_H
#define TRANSPILER_H

#include <stddef.h>

struct Transpiler {
    char *output;
    size_t length;
    size_t capacity;
    int indent_level;
    int uses_terminal;
};

int transpiler_init(struct Transpiler *transpiler);
int transpiler_write(struct Transpiler *transpiler, const char *text);
int transpiler_write_indent(struct Transpiler *transpiler);
int transpiler_newline(struct Transpiler *transpiler);
void transpiler_close(struct Transpiler *transpiler);

int transpiler_write_header(struct Transpiler *transpiler);
int transpiler_main_start(struct Transpiler *transpiler);
int transpiler_main_end(struct Transpiler *transpiler);
int transpiler_block_end(struct Transpiler *transpiler);

int transpiler_write_variable(
    struct Transpiler *transpiler,
    const char *type,
    const char *name,
    const char *value
);

int transpiler_write_assignment(
    struct Transpiler *transpiler,
    const char *name,
    const char *value
);

int transpiler_write_return(
    struct Transpiler *transpiler,
    const char *value
);

int transpiler_write_if(
    struct Transpiler *transpiler,
    const char *condition
);

int transpiler_write_else(struct Transpiler *transpiler);

int transpiler_write_while(
    struct Transpiler *transpiler,
    const char *condition
);

int transpiler_write_for(
    struct Transpiler *transpiler,
    const char *header
);

int transpiler_write_terminal_log(
    struct Transpiler *transpiler,
    const char *message
);

int transpiler_write_terminal_log_args(
    struct Transpiler *transpiler,
    const char *arguments
);

int transpiler_write_function_prototype(
    struct Transpiler *transpiler,
    const char *name,
    const char *parameters,
    const char *result_type
);

int transpiler_write_function_result_type(
    struct Transpiler *transpiler,
    const char *name,
    const char *fields
);

int transpiler_function_start(
    struct Transpiler *transpiler,
    const char *result_type,
    const char *name,
    const char *parameters
);

int transpiler_function_return_field(
    struct Transpiler *transpiler,
    const char *field,
    const char *value
);

int transpiler_function_end(
    struct Transpiler *transpiler
);

int transpiler_write_raw(struct Transpiler *transpiler, const char *text);

#endif
