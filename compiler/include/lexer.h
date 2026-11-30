
#ifndef LEXER_H
#define LEXER_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum TokenType {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_STRING,
    TOKEN_OPERATOR,
    TOKEN_SEPARATOR,
    TOKEN_EOF,
    TOKEN_UNKNOWN
};

struct Token {
    enum TokenType type;
    char *value;
    int line;
};

struct Lexer {
    char *source;
    int position;
    int line;
};

struct Lexer lexer_init(char *source);
char lexer_advance(struct Lexer *lexer);
char lexer_peek(struct Lexer *lexer);
void lexer_skip_whitespace(struct Lexer *lexer);
struct Token lexer_next_token(struct Lexer *lexer);
enum TokenType lexer_check_keyword(char *value);

#endif
