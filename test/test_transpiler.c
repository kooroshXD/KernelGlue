#include <stdio.h>
#include "../compiler/include/transpiler.h"

int main(void)
{
    struct Transpiler transpiler;

    if (!transpiler_init(&transpiler)) {
        return 1;
    }

    transpiler_write_header(&transpiler);
    transpiler_main_start(&transpiler);

    transpiler_write_variable(
        &transpiler, "int", "number", "10"
    );

    transpiler_write_if(
        &transpiler, "number > 5"
    );

    transpiler_write_assignment(
        &transpiler, "number", "20"
    );

    transpiler_block_end(&transpiler);
    transpiler_main_end(&transpiler);

    printf("%s", transpiler.output);

    transpiler_close(&transpiler);

    return 0;
}
