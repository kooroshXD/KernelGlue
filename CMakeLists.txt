
cmake_minimum_required(VERSION 3.15)

project(KernelGlue VERSION 0.5.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Runtime
add_library(glue_runtime STATIC
    runtime/src/glue_runtime.c
)

target_include_directories(glue_runtime PUBLIC
    runtime/include
    libraries
)

# Compiler
add_executable(kgc
    compiler/src/main.c
    compiler/src/lexer.c
    compiler/src/parser.c
    compiler/src/semantic.c
    compiler/src/transpiler.c
)

target_include_directories(kgc PRIVATE
    compiler/include
    libraries
)

target_link_libraries(kgc PRIVATE
    glue_runtime
)

# Libraries
add_library(glue_math STATIC
    libraries/math/math.c
)

target_include_directories(glue_math PUBLIC
    libraries/math
    libraries
)

add_library(glue_string STATIC
    libraries/string/string.c
)

target_include_directories(glue_string PUBLIC
    libraries/string
    libraries
)

add_library(glue_terminal STATIC
    libraries/terminal/terminal.c
)

target_include_directories(glue_terminal PUBLIC
    libraries/terminal
    libraries
)

# Tests
enable_testing()

add_executable(glue_tests
    test/test.c
    test/test_memory.c
    test/test_transpiler.c
)

target_include_directories(glue_tests PRIVATE
    compiler/include
    runtime/include
    libraries
)

target_link_libraries(glue_tests PRIVATE
    glue_runtime
    glue_math
    glue_string
    glue_terminal
)

add_test(NAME KernelGlueTests COMMAND glue_tests)
