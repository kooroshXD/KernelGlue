
#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "transpiler.h"

#define PARSER_MAX_FUNCTIONS 64
#define PARSER_MAX_PARAMETERS 16
#define PARSER_MAX_RETURNS 16

struct FunctionParameter {
    char type[32];
    char name[64];
};

struct FunctionReturn {
    char type[32];
    char name[64];
    int assigned;
};

struct FunctionDefinition {
    char name[64];

    struct FunctionParameter parameters[PARSER_MAX_PARAMETERS];
    int parameter_count;

    struct FunctionReturn returns[PARSER_MAX_RETURNS];
    int return_count;

    int defined;
};

struct Parser {
    struct Lexer lexer;
    struct Token current_token;
    struct Transpiler *transpiler;

    struct FunctionDefinition functions[PARSER_MAX_FUNCTIONS];
    int function_count;

    int inside_function;
    int current_function;
};

struct Parser parser_init(struct Lexer lexer, struct Transpiler *transpiler);

void parser_advance(struct Parser *parser);

int parser_expect(
    struct Parser *parser,
    enum TokenType type,
    const char *value
);

int parser_parse_program(struct Parser *parser);
int parser_parse_main(struct Parser *parser);
int parser_parse_main_body(struct Parser *parser);

int parser_parse_function_prototype(struct Parser *parser);
int parser_parse_function_body(struct Parser *parser);

int parser_parse_return(struct Parser *parser);
int parser_parse_variable(struct Parser *parser);
int parser_parse_assignment(struct Parser *parser);
int parser_parse_global(struct Parser *parser);

int parser_parse_if(struct Parser *parser);
int parser_parse_while(struct Parser *parser);
int parser_parse_for(struct Parser *parser);

#endif
