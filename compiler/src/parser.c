
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static int parser_parse_statement(struct Parser *parser);
static int parser_parse_expression(struct Parser *parser, char *output, size_t size, int precedence);
static int parser_parse_primary(struct Parser *parser, char *output, size_t size);
static int parser_parse_call(struct Parser *parser, const char *name, char *output, size_t size);
static int parser_parse_terminal_log(struct Parser *parser);
static int parser_parse_import(struct Parser *parser);
static int parser_parse_type(struct Parser *parser, char *output, size_t size);
static int parser_parse_parameters(struct Parser *parser, char *output, size_t size, struct FunctionDefinition *function);
static int parser_parse_block(struct Parser *parser);
static int parser_parse_body_contents(struct Parser *parser);
static int parser_parse_function_body_by_index(struct Parser *parser, int index);
static int parser_operator_precedence(const char *operator);
static int parser_error(struct Parser *parser, const char *message);
static int parser_append(char *output, size_t size, const char *format, ...);

struct Parser parser_init(struct Lexer lexer, struct Transpiler *transpiler)
{
    struct Parser parser;

    memset(&parser, 0, sizeof(parser));

    parser.lexer = lexer;
    parser.transpiler = transpiler;
    parser.current_token = lexer_next_token(&parser.lexer);
    parser.current_function = -1;

    return parser;
}

void parser_advance(struct Parser *parser)
{
    if (parser->current_token.value)
        free(parser->current_token.value);

    parser->current_token = lexer_next_token(&parser->lexer);
}

int parser_expect(struct Parser *parser, enum TokenType type, const char *value)
{
    if (parser->current_token.type != type)
        return parser_error(parser, "Unexpected token type.");

    if (value && strcmp(parser->current_token.value, value) != 0)
        return parser_error(parser, "Unexpected token.");

    parser_advance(parser);
    return 1;
}

static int parser_error(struct Parser *parser, const char *message)
{
    fprintf(
        stderr,
        "GLUE parser error at line %d: %s Token: '%s'\n",
        parser->current_token.line,
        message,
        parser->current_token.value ? parser->current_token.value : "EOF"
    );

    return 0;
}

static int parser_append(char *output, size_t size, const char *format, ...)
{
    size_t length = strlen(output);

    if (length >= size)
        return 0;

    va_list args;
    va_start(args, format);

    int result = vsnprintf(output + length, size - length, format, args);

    va_end(args);

    return result >= 0 && (size_t)result < size - length;
}

static int parser_parse_type(struct Parser *parser, char *output, size_t size)
{
    if (parser->current_token.type != TOKEN_KEYWORD &&
        parser->current_token.type != TOKEN_IDENTIFIER)
    {
        return parser_error(parser, "Expected a type.");
    }

    snprintf(output, size, "%s", parser->current_token.value);

    parser_advance(parser);

    return 1;
}

static int parser_parse_parameters(
    struct Parser *parser,
    char *output,
    size_t size,
    struct FunctionDefinition *function
)
{
    output[0] = '\0';

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    int count = 0;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, ")") != 0
    )
    {
        if (count >= PARSER_MAX_PARAMETERS)
            return parser_error(parser, "Too many parameters.");

        char type[32];
        char name[64];

        if (!parser_parse_type(parser, type, sizeof(type)))
            return 0;

        if (parser->current_token.type != TOKEN_IDENTIFIER)
            return parser_error(parser, "Expected parameter name.");

        snprintf(name, sizeof(name), "%s", parser->current_token.value);

        if (function)
        {
            snprintf(
                function->parameters[count].type,
                sizeof(function->parameters[count].type),
                "%s",
                type
            );

            snprintf(
                function->parameters[count].name,
                sizeof(function->parameters[count].name),
                "%s",
                name
            );
        }

        if (count > 0)
        {
            if (!parser_append(output, size, ", "))
                return 0;
        }

        if (!parser_append(output, size, "%s %s", type, name))
            return 0;

        count++;

        parser_advance(parser);

        if (strcmp(parser->current_token.value, ",") == 0)
        {
            parser_advance(parser);
            continue;
        }

        break;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (function)
        function->parameter_count = count;

    return 1;
}

static int parser_parse_import(struct Parser *parser)
{
    if (!parser_expect(parser, TOKEN_OPERATOR, "@"))
        return 0;

    if (
        parser->current_token.type != TOKEN_IDENTIFIER ||
        strcmp(parser->current_token.value, "using") != 0
    )
    {
        return parser_error(parser, "Expected 'using'.");
    }

    parser_advance(parser);

    if (parser->current_token.type != TOKEN_IDENTIFIER)
        return parser_error(parser, "Expected library name.");

    if (strcmp(parser->current_token.value, "terminal") == 0)
        parser->transpiler->uses_terminal = 1;

    parser_advance(parser);

    return 1;
}

int parser_parse_function_prototype(struct Parser *parser)
{
    if (parser->function_count >= PARSER_MAX_FUNCTIONS)
        return parser_error(parser, "Too many functions.");

    parser_advance(parser);

    if (parser->current_token.type != TOKEN_IDENTIFIER)
        return parser_error(parser, "Expected function name.");

    struct FunctionDefinition *function =
        &parser->functions[parser->function_count];

    memset(function, 0, sizeof(*function));

    snprintf(
        function->name,
        sizeof(function->name),
        "%s",
        parser->current_token.value
    );

    parser_advance(parser);

    char parameters[1024];

    if (!parser_parse_parameters(
        parser,
        parameters,
        sizeof(parameters),
        function
    ))
    {
        return 0;
    }

    if (!parser_expect(parser, TOKEN_OPERATOR, "->"))
        return 0;

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, ")") != 0
    )
    {
        if (function->return_count >= PARSER_MAX_RETURNS)
            return parser_error(parser, "Too many return values.");

        struct FunctionReturn *result =
            &function->returns[function->return_count];

        if (!parser_parse_type(parser, result->type, sizeof(result->type)))
            return 0;

        if (parser->current_token.type != TOKEN_IDENTIFIER)
            return parser_error(parser, "Expected return field name.");

        snprintf(
            result->name,
            sizeof(result->name),
            "%s",
            parser->current_token.value
        );

        parser_advance(parser);

        function->return_count++;

        if (strcmp(parser->current_token.value, ",") == 0)
        {
            parser_advance(parser);
            continue;
        }

        break;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!parser_expect(parser, TOKEN_SEPARATOR, ";"))
        return 0;

    if (function->return_count == 0)
        return parser_error(parser, "Function needs at least one return value.");

    char fields[2048] = "";
    char result_type[128];

    for (int i = 0; i < function->return_count; i++)
    {
        if (!parser_append(
            fields,
            sizeof(fields),
            "    %s %s;\n",
            function->returns[i].type,
            function->returns[i].name
        ))
        {
            return 0;
        }
    }

    snprintf(
        result_type,
        sizeof(result_type),
        "%s_result",
        function->name
    );

    if (!transpiler_write_function_result_type(
        parser->transpiler,
        function->name,
        fields
    ))
    {
        return 0;
    }

    if (!transpiler_write_function_prototype(
        parser->transpiler,
        function->name,
        parameters,
        result_type
    ))
    {
        return 0;
    }

    parser->function_count++;

    return 1;
}

static int parser_operator_precedence(const char *operator)
{
    if (strcmp(operator, "||") == 0) return 1;
    if (strcmp(operator, "&&") == 0) return 2;

    if (
        strcmp(operator, "==") == 0 ||
        strcmp(operator, "!=") == 0
    )
        return 3;

    if (
        strcmp(operator, "<") == 0 ||
        strcmp(operator, ">") == 0 ||
        strcmp(operator, "<=") == 0 ||
        strcmp(operator, ">=") == 0
    )
        return 4;

    if (
        strcmp(operator, "+") == 0 ||
        strcmp(operator, "-") == 0
    )
        return 5;

    if (
        strcmp(operator, "*") == 0 ||
        strcmp(operator, "/") == 0 ||
        strcmp(operator, "%") == 0
    )
        return 6;

    return 0;
}

static int parser_parse_call(
    struct Parser *parser,
    const char *name,
    char *output,
    size_t size
)
{
    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    if (!parser_append(output, size, "%s(", name))
        return 0;

    int first = 1;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, ")") != 0
    )
    {
        char argument[2048] = "";

        if (!parser_parse_expression(
            parser,
            argument,
            sizeof(argument),
            1
        ))
        {
            return 0;
        }

        if (!first)
        {
            if (!parser_append(output, size, ", "))
                return 0;
        }

        if (!parser_append(output, size, "%s", argument))
            return 0;

        first = 0;

        if (strcmp(parser->current_token.value, ",") == 0)
        {
            parser_advance(parser);
            continue;
        }

        break;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!parser_append(output, size, ")"))
        return 0;

    if (strcmp(parser->current_token.value, "[") == 0)
    {
        parser_advance(parser);

        if (parser->current_token.type != TOKEN_NUMBER)
            return parser_error(parser, "Expected return index.");

        int index = atoi(parser->current_token.value);

        parser_advance(parser);

        if (!parser_expect(parser, TOKEN_SEPARATOR, "]"))
            return 0;

        struct FunctionDefinition *function = NULL;

        for (int i = 0; i < parser->function_count; i++)
        {
            if (strcmp(parser->functions[i].name, name) == 0)
            {
                function = &parser->functions[i];
                break;
            }
        }

        if (
            !function ||
            index < 0 ||
            index >= function->return_count
        )
        {
            return parser_error(parser, "Invalid function return index.");
        }

        if (!parser_append(
            output,
            size,
            ".%s",
            function->returns[index].name
        ))
        {
            return 0;
        }
    }

    return 1;
}

static int parser_parse_primary(
    struct Parser *parser,
    char *output,
    size_t size
)
{
    output[0] = '\0';

    if (parser->current_token.type == TOKEN_NUMBER)
    {
        snprintf(output, size, "%s", parser->current_token.value);
        parser_advance(parser);
        return 1;
    }

    if (parser->current_token.type == TOKEN_STRING)
    {
        const char *value = parser->current_token.value;

        if (value[0] == '"')
            snprintf(output, size, "%s", value);
        else
            snprintf(output, size, "\"%s\"", value);

        parser_advance(parser);
        return 1;
    }

    if (
        parser->current_token.type == TOKEN_OPERATOR &&
        (
            strcmp(parser->current_token.value, "-") == 0 ||
            strcmp(parser->current_token.value, "+") == 0 ||
            strcmp(parser->current_token.value, "!") == 0
        )
    )
    {
        char operator[8];

        snprintf(
            operator,
            sizeof(operator),
            "%s",
            parser->current_token.value
        );

        parser_advance(parser);

        char value[2048] = "";

        if (!parser_parse_primary(parser, value, sizeof(value)))
            return 0;

        return parser_append(output, size, "%s%s", operator, value);
    }

    if (strcmp(parser->current_token.value, "(") == 0)
    {
        parser_advance(parser);

        char expression[2048] = "";

        if (!parser_parse_expression(
            parser,
            expression,
            sizeof(expression),
            1
        ))
        {
            return 0;
        }

        if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
            return 0;

        return parser_append(output, size, "(%s)", expression);
    }

    if (parser->current_token.type == TOKEN_IDENTIFIER)
    {
        char name[128];

        snprintf(name, sizeof(name), "%s", parser->current_token.value);

        parser_advance(parser);

        if (strcmp(parser->current_token.value, "(") == 0)
        {
            return parser_parse_call(
                parser,
                name,
                output,
                size
            );
        }

        if (strcmp(parser->current_token.value, ".") == 0)
        {
            parser_advance(parser);

            if (parser->current_token.type != TOKEN_IDENTIFIER)
                return parser_error(parser, "Expected member name.");

            char member[128];

            snprintf(
                member,
                sizeof(member),
                "%s",
                parser->current_token.value
            );

            parser_advance(parser);

            return parser_append(
                output,
                size,
                "%s.%s",
                name,
                member
            );
        }

        snprintf(output, size, "%s", name);

        return 1;
    }

    return parser_error(parser, "Invalid expression.");
}

static int parser_parse_expression(
    struct Parser *parser,
    char *output,
    size_t size,
    int precedence
)
{
    char left[2048] = "";

    if (!parser_parse_primary(parser, left, sizeof(left)))
        return 0;

    while (parser->current_token.type == TOKEN_OPERATOR)
    {
        int current_precedence =
            parser_operator_precedence(parser->current_token.value);

        if (
            current_precedence == 0 ||
            current_precedence < precedence
        )
        {
            break;
        }

        char operator[8];

        snprintf(
            operator,
            sizeof(operator),
            "%s",
            parser->current_token.value
        );

        parser_advance(parser);

        char right[2048] = "";

        if (!parser_parse_expression(
            parser,
            right,
            sizeof(right),
            current_precedence + 1
        ))
        {
            return 0;
        }

        char combined[4096];

        snprintf(
            combined,
            sizeof(combined),
            "(%s %s %s)",
            left,
            operator,
            right
        );

        snprintf(left, sizeof(left), "%s", combined);
    }

    snprintf(output, size, "%s", left);

    return 1;
}

static int parser_parse_terminal_log(struct Parser *parser)
{
    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_SEPARATOR, "."))
        return 0;

    if (
        parser->current_token.type != TOKEN_IDENTIFIER ||
        strcmp(parser->current_token.value, "log") != 0
    )
    {
        return parser_error(parser, "Expected terminal.log.");
    }

    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    char arguments[4096] = "";
    int first = 1;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, ")") != 0
    )
    {
        char argument[2048] = "";

        if (!parser_parse_expression(
            parser,
            argument,
            sizeof(argument),
            1
        ))
        {
            return 0;
        }

        if (!first)
        {
            if (!parser_append(arguments, sizeof(arguments), ", "))
                return 0;
        }

        if (!parser_append(
            arguments,
            sizeof(arguments),
            "%s",
            argument
        ))
        {
            return 0;
        }

        first = 0;

        if (strcmp(parser->current_token.value, ",") == 0)
        {
            parser_advance(parser);
            continue;
        }

        break;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!parser_expect(parser, TOKEN_SEPARATOR, ";"))
        return 0;

    return transpiler_write_terminal_log_args(
        parser->transpiler,
        arguments
    );
}

int parser_parse_return(struct Parser *parser)
{
    parser_advance(parser);

    if (parser->inside_function)
    {
        if (parser->current_function < 0)
            return parser_error(parser, "Invalid function context.");

        struct FunctionDefinition *function =
            &parser->functions[parser->current_function];

        char expression[2048] = "";

        if (!parser_parse_expression(
            parser,
            expression,
            sizeof(expression),
            1
        ))
        {
            return 0;
        }

        if (!parser_expect(parser, TOKEN_KEYWORD, "as"))
            return 0;

        if (parser->current_token.type != TOKEN_IDENTIFIER)
            return parser_error(parser, "Expected return field name.");

        int found = -1;

        for (int i = 0; i < function->return_count; i++)
        {
            if (
                strcmp(
                    function->returns[i].name,
                    parser->current_token.value
                ) == 0
            )
            {
                found = i;
                break;
            }
        }

        if (found < 0)
            return parser_error(parser, "Unknown return field.");

        if (function->returns[found].assigned)
            return parser_error(parser, "Return field assigned more than once.");

        function->returns[found].assigned = 1;

        if (!transpiler_function_return_field(
            parser->transpiler,
            function->returns[found].name,
            expression
        ))
        {
            return 0;
        }

        parser_advance(parser);

        return parser_expect(parser, TOKEN_SEPARATOR, ";");
    }

    char expression[2048] = "0";

    if (strcmp(parser->current_token.value, ";") != 0)
    {
        if (!parser_parse_expression(
            parser,
            expression,
            sizeof(expression),
            1
        ))
        {
            return 0;
        }
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ";"))
        return 0;

    return transpiler_write_return(
        parser->transpiler,
        expression
    );
}

int parser_parse_variable(struct Parser *parser)
{
    char type[32];
    char name[64];
    char value[2048] = "0";

    if (!parser_parse_type(parser, type, sizeof(type)))
        return 0;

    if (parser->current_token.type != TOKEN_IDENTIFIER)
        return parser_error(parser, "Expected variable name.");

    snprintf(name, sizeof(name), "%s", parser->current_token.value);

    parser_advance(parser);

    if (strcmp(parser->current_token.value, "=") == 0)
    {
        parser_advance(parser);

        if (!parser_parse_expression(
            parser,
            value,
            sizeof(value),
            1
        ))
        {
            return 0;
        }
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ";"))
        return 0;

    return transpiler_write_variable(
        parser->transpiler,
        type,
        name,
        value
    );
}

int parser_parse_assignment(struct Parser *parser)
{
    char name[128];

    snprintf(name, sizeof(name), "%s", parser->current_token.value);

    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_OPERATOR, "="))
        return 0;

    char value[2048] = "";

    if (!parser_parse_expression(
        parser,
        value,
        sizeof(value),
        1
    ))
    {
        return 0;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ";"))
        return 0;

    return transpiler_write_assignment(
        parser->transpiler,
        name,
        value
    );
}

int parser_parse_if(struct Parser *parser)
{
    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    char condition[2048] = "";

    if (!parser_parse_expression(
        parser,
        condition,
        sizeof(condition),
        1
    ))
    {
        return 0;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!transpiler_write_if(parser->transpiler, condition))
        return 0;

    if (!parser_parse_block(parser))
        return 0;

    if (
        parser->current_token.type == TOKEN_KEYWORD &&
        strcmp(parser->current_token.value, "else") == 0
    )
    {
        parser_advance(parser);

        if (!transpiler_write_else(parser->transpiler))
            return 0;

        if (!parser_parse_block(parser))
            return 0;
    }

    return 1;
}

int parser_parse_while(struct Parser *parser)
{
    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    char condition[2048] = "";

    if (!parser_parse_expression(
        parser,
        condition,
        sizeof(condition),
        1
    ))
    {
        return 0;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!transpiler_write_while(parser->transpiler, condition))
        return 0;

    return parser_parse_block(parser);
}

int parser_parse_for(struct Parser *parser)
{
    parser_advance(parser);

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    char header[1024] = "";

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, ")") != 0
    )
    {
        const char *value = parser->current_token.value;

        if (!parser_append(header, sizeof(header), "%s", value))
            return 0;

        if (
            parser->current_token.type == TOKEN_IDENTIFIER ||
            parser->current_token.type == TOKEN_KEYWORD ||
            parser->current_token.type == TOKEN_NUMBER
        )
        {
            if (!parser_append(header, sizeof(header), " "))
                return 0;
        }

        parser_advance(parser);
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!transpiler_write_for(parser->transpiler, header))
        return 0;

    return parser_parse_block(parser);
}

int parser_parse_global(struct Parser *parser)
{
    parser_advance(parser);

    return parser_parse_variable(parser);
}

static int parser_parse_block(struct Parser *parser)
{
    if (!parser_expect(parser, TOKEN_SEPARATOR, "{"))
        return 0;

    parser->transpiler->indent_level++;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, "}") != 0
    )
    {
        if (!parser_parse_statement(parser))
            return 0;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, "}"))
        return 0;

    return transpiler_block_end(parser->transpiler);
}

static int parser_parse_body_contents(struct Parser *parser)
{
    if (!parser_expect(parser, TOKEN_SEPARATOR, "{"))
        return 0;

    while (
        parser->current_token.type != TOKEN_EOF &&
        strcmp(parser->current_token.value, "}") != 0
    )
    {
        if (!parser_parse_statement(parser))
            return 0;
    }

    if (!parser_expect(parser, TOKEN_SEPARATOR, "}"))
        return 0;

    return 1;
}

static int parser_parse_statement(struct Parser *parser)
{
    if (parser->current_token.type == TOKEN_KEYWORD)
    {
        const char *value = parser->current_token.value;

        if (
            strcmp(value, "int") == 0 ||
            strcmp(value, "char") == 0
        )
        {
            return parser_parse_variable(parser);
        }

        if (strcmp(value, "return") == 0)
            return parser_parse_return(parser);

        if (strcmp(value, "if") == 0)
            return parser_parse_if(parser);

        if (strcmp(value, "while") == 0)
            return parser_parse_while(parser);

        if (strcmp(value, "for") == 0)
            return parser_parse_for(parser);

        if (strcmp(value, "global") == 0)
            return parser_parse_global(parser);
    }

    if (parser->current_token.type == TOKEN_IDENTIFIER)
    {
        if (strcmp(parser->current_token.value, "terminal") == 0)
            return parser_parse_terminal_log(parser);

        return parser_parse_assignment(parser);
    }

    return parser_error(parser, "Unknown statement.");
}

static int parser_parse_function_body_by_index(
    struct Parser *parser,
    int index
)
{
    struct FunctionDefinition *function = &parser->functions[index];

    if (function->defined)
        return parser_error(parser, "Function defined more than once.");

    char parameters[1024] = "";
    char result_type[128];

    for (int i = 0; i < function->parameter_count; i++)
    {
        if (i > 0)
        {
            if (!parser_append(parameters, sizeof(parameters), ", "))
                return 0;
        }

        if (!parser_append(
            parameters,
            sizeof(parameters),
            "%s %s",
            function->parameters[i].type,
            function->parameters[i].name
        ))
        {
            return 0;
        }
    }

    snprintf(
        result_type,
        sizeof(result_type),
        "%s_result",
        function->name
    );

    parser->current_function = index;
    parser->inside_function = 1;

    if (!transpiler_function_start(
        parser->transpiler,
        result_type,
        function->name,
        parameters
    ))
    {
        return 0;
    }

    if (!transpiler_write_indent(parser->transpiler))
        return 0;

    if (!transpiler_write(parser->transpiler, result_type))
        return 0;

    if (!transpiler_write(parser->transpiler, " __result;"))
        return 0;

    if (!transpiler_newline(parser->transpiler))
        return 0;

    if (!parser_parse_body_contents(parser))
        return 0;

    for (int i = 0; i < function->return_count; i++)
    {
        if (!function->returns[i].assigned)
            return parser_error(parser, "A return field was not assigned.");
    }

    if (!transpiler_function_end(parser->transpiler))
        return 0;

    function->defined = 1;

    parser->inside_function = 0;
    parser->current_function = -1;

    return 1;
}

int parser_parse_function_body(struct Parser *parser)
{
    if (parser->current_token.type != TOKEN_IDENTIFIER)
        return parser_error(parser, "Expected function name.");

    char name[64];

    snprintf(name, sizeof(name), "%s", parser->current_token.value);

    parser_advance(parser);

    int index = -1;

    for (int i = 0; i < parser->function_count; i++)
    {
        if (strcmp(parser->functions[i].name, name) == 0)
        {
            index = i;
            break;
        }
    }

    if (index < 0)
        return parser_error(parser, "Function body has no prototype.");

    return parser_parse_function_body_by_index(parser, index);
}

int parser_parse_main_body(struct Parser *parser)
{
    return parser_parse_body_contents(parser);
}

int parser_parse_main(struct Parser *parser)
{
    if (!parser_expect(parser, TOKEN_KEYWORD, "int"))
        return 0;

    if (!parser_expect(parser, TOKEN_IDENTIFIER, "main"))
        return 0;

    if (!parser_expect(parser, TOKEN_SEPARATOR, "("))
        return 0;

    if (!parser_expect(parser, TOKEN_SEPARATOR, ")"))
        return 0;

    if (!transpiler_main_start(parser->transpiler))
        return 0;

    if (!parser_parse_main_body(parser))
        return 0;

    return transpiler_main_end(parser->transpiler);
}

int parser_parse_program(struct Parser *parser)
{
    while (
        parser->current_token.type == TOKEN_OPERATOR &&
        strcmp(parser->current_token.value, "@") == 0
    )
    {
        if (!parser_parse_import(parser))
            return 0;
    }

    if (!transpiler_write_header(parser->transpiler))
        return 0;

    while (
        parser->current_token.type == TOKEN_KEYWORD &&
        strcmp(parser->current_token.value, "fun") == 0
    )
    {
        if (!parser_parse_function_prototype(parser))
            return 0;
    }

    while (
        parser->current_token.type == TOKEN_KEYWORD &&
        strcmp(parser->current_token.value, "global") == 0
    )
    {
        if (!parser_parse_global(parser))
            return 0;
    }

    if (!parser_parse_main(parser))
        return 0;

    while (parser->current_token.type != TOKEN_EOF)
    {
        if (!parser_parse_function_body(parser))
            return 0;
    }

    for (int i = 0; i < parser->function_count; i++)
    {
        if (!parser->functions[i].defined)
        {
            fprintf(
                stderr,
                "GLUE parser error: Function '%s' has no body.\n",
                parser->functions[i].name
            );

            return 0;
        }
    }

    return 1;
}
