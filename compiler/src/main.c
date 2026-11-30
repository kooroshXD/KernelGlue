
#include <stdio.h>
#include <stdlib.h>

#include "lexer.h"
#include "parser.h"
#include "transpiler.h"

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Please enter the GLUE file path.\n");
        return 1;
    }

    FILE *input_file = fopen(argv[1], "rb");

    if (input_file == NULL)
    {
        printf("Cannot open file: %s\n", argv[1]);
        return 1;
    }

    if (fseek(input_file, 0, SEEK_END) != 0)
    {
        printf("Cannot seek input file.\n");
        fclose(input_file);
        return 1;
    }

    long file_size = ftell(input_file);

    if (file_size < 0)
    {
        printf("Cannot determine file size.\n");
        fclose(input_file);
        return 1;
    }

    rewind(input_file);

    char *source = malloc((size_t)file_size + 1);

    if (source == NULL)
    {
        printf("Memory allocation failed.\n");
        fclose(input_file);
        return 1;
    }

    size_t bytes_read = fread(source, 1, (size_t)file_size, input_file);
    fclose(input_file);

    if (bytes_read != (size_t)file_size)
    {
        printf("Cannot read file completely.\n");
        free(source);
        return 1;
    }

    source[bytes_read] = '\0';

    struct Transpiler transpiler;

    if (!transpiler_init(&transpiler))
    {
        printf("Transpiler initialization failed.\n");
        free(source);
        return 1;
    }

    struct Lexer lexer = lexer_init(source);

    struct Parser parser = parser_init(lexer, &transpiler);

    int result = parser_parse_program(&parser);

    if (result)
    {
        FILE *output_file = fopen("build/generated/output.c", "w");

        if (output_file == NULL)
        {
            printf("Cannot create build/generated/output.c\n");
            result = 0;
        }
        else
        {
            if (fputs(transpiler.output, output_file) == EOF)
            {
                printf("Cannot write generated C code.\n");
                result = 0;
            }

            if (fclose(output_file) != 0)
            {
                printf("Cannot close generated C file.\n");
                result = 0;
            }

            if (result)
                printf("C code generated successfully: build/generated/output.c\n");
        }
    }
    else
    {
        printf("Invalid syntax or code generation error.\n");
    }

    free(parser.current_token.value);
    transpiler_close(&transpiler);
    free(source);

    return result ? 0 : 1;
}
