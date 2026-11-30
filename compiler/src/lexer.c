
#include "lexer.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Lexer lexer_init(char *source)
{
    struct Lexer lexer;

    lexer.source = source;
    lexer.position = 0;
    lexer.line = 1;

    return lexer;
}

char lexer_advance(struct Lexer *lexer)
{
    if (lexer == NULL || lexer->source == NULL)
        return '\0';

    char ch = lexer->source[lexer->position];

    if (ch != '\0')
        lexer->position++;

    return ch;
}

char lexer_peek(struct Lexer *lexer)
{
    if (lexer == NULL || lexer->source == NULL)
        return '\0';

    if (lexer->source[lexer->position] == '\0')
        return '\0';

    return lexer->source[lexer->position + 1];
}

void lexer_skip_whitespace(struct Lexer *lexer)
{
    if (lexer == NULL || lexer->source == NULL)
        return;

    while (lexer->source[lexer->position] != '\0')
    {
        char ch = lexer->source[lexer->position];

        if (ch == '\n')
        {
            lexer->line++;
            lexer->position++;
        }
        else if (
            ch == ' ' ||
            ch == '\t' ||
            ch == '\r'
        )
        {
            lexer->position++;
        }
        else
        {
            break;
        }
    }
}

static struct Token lexer_make_token(
    struct Lexer *lexer,
    enum TokenType type,
    int start,
    int length
)
{
    struct Token token;

    token.type = type;
    token.value = NULL;
    token.line = lexer->line;

    if (length < 0)
    {
        token.type = TOKEN_UNKNOWN;
        return token;
    }

    token.value = malloc((size_t)length + 1);

    if (token.value == NULL)
    {
        token.type = TOKEN_UNKNOWN;
        return token;
    }

    memcpy(
        token.value,
        lexer->source + start,
        (size_t)length
    );

    token.value[length] = '\0';

    return token;
}

struct Token lexer_next_token(struct Lexer *lexer)
{
    struct Token token;

    token.type = TOKEN_UNKNOWN;
    token.value = NULL;
    token.line = lexer->line;

    if (lexer == NULL || lexer->source == NULL)
        return token;

    lexer_skip_whitespace(lexer);

    token.line = lexer->line;

    char current = lexer->source[lexer->position];

    if (current == '\0')
    {
        token.type = TOKEN_EOF;
        return token;
    }

    int start = lexer->position;

    if (
        current == '_' ||
        isalpha((unsigned char)current)
    )
    {
        while (1)
        {
            current = lexer->source[lexer->position];

            if (
                current == '_' ||
                isalnum((unsigned char)current)
            )
            {
                lexer->position++;
            }
            else
            {
                break;
            }
        }

        int length = lexer->position - start;

        token = lexer_make_token(
            lexer,
            TOKEN_IDENTIFIER,
            start,
            length
        );

        if (token.value != NULL)
            token.type = lexer_check_keyword(token.value);

        return token;
    }

    if (isdigit((unsigned char)current))
    {
        while (
            isdigit(
                (unsigned char)lexer->source[lexer->position]
            )
        )
        {
            lexer->position++;
        }

        return lexer_make_token(
            lexer,
            TOKEN_NUMBER,
            start,
            lexer->position - start
        );
    }

    if (current == '"')
    {
        lexer->position++;

        while (lexer->source[lexer->position] != '\0')
        {
            current = lexer->source[lexer->position];

            if (current == '\\')
            {
                if (lexer->source[lexer->position + 1] != '\0')
                {
                    lexer->position += 2;
                    continue;
                }
            }

            if (current == '"')
                break;

            if (current == '\n')
                lexer->line++;

            lexer->position++;
        }

        if (lexer->source[lexer->position] != '"')
        {
            token.type = TOKEN_UNKNOWN;
            return token;
        }

        int string_start = start + 1;
        int length = lexer->position - string_start;

        token = lexer_make_token(
            lexer,
            TOKEN_STRING,
            string_start,
            length
        );

        lexer->position++;

        return token;
    }

    char next = lexer->source[lexer->position + 1];

    if (
        (current == '+' && next == '+') ||
        (current == '-' && next == '-') ||
        (current == '-' && next == '>') ||
        (current == '=' && next == '=') ||
        (current == '!' && next == '=') ||
        (current == '>' && next == '=') ||
        (current == '<' && next == '=') ||
        (current == '&' && next == '&') ||
        (current == '|' && next == '|')
    )
    {
        lexer->position += 2;

        return lexer_make_token(
            lexer,
            TOKEN_OPERATOR,
            start,
            2
        );
    }

    if (
        current == '+' ||
        current == '-' ||
        current == '*' ||
        current == '/' ||
        current == '%' ||
        current == '=' ||
        current == '!' ||
        current == '>' ||
        current == '<' ||
        current == '&' ||
        current == '|' ||
        current == '@'
    )
    {
        lexer->position++;

        return lexer_make_token(
            lexer,
            TOKEN_OPERATOR,
            start,
            1
        );
    }

    if (
        current == '(' ||
        current == ')' ||
        current == '{' ||
        current == '}' ||
        current == '[' ||
        current == ']' ||
        current == ',' ||
        current == ';' ||
        current == '.'
    )
    {
        lexer->position++;

        return lexer_make_token(
            lexer,
            TOKEN_SEPARATOR,
            start,
            1
        );
    }

    lexer->position++;

    return token;
}

enum TokenType lexer_check_keyword(char *value)
{
    if (value == NULL)
        return TOKEN_UNKNOWN;

    const char *keywords[] = {
        "for",
        "if",
        "else",
        "global",
        "int",
        "while",
        "char",
        "return",
        "fun",
        "as"
    };

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t i = 0; i < count; i++)
    {
        if (strcmp(value, keywords[i]) == 0)
            return TOKEN_KEYWORD;
    }

    return TOKEN_IDENTIFIER;
}
