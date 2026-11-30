
@echo off
title GLUE Compiler

echo [1/3] Building GLUE compiler...
gcc compiler/src/main.c compiler/src/lexer.c compiler/src/parser.c compiler/src/transpiler.c -I compiler/include -o build/bin/glue.exe
if errorlevel 1 goto error

echo [2/3] Transpiling GLUE to C...
build\bin\glue.exe examples\hello.glue
if errorlevel 1 goto error

echo [3/3] Compiling generated C...
gcc build\generated\output.c libraries\terminal\terminal.c -o build\bin\output.exe
if errorlevel 1 goto error

echo [SUCCESS] Running program...
build\bin\output.exe

pause
exit /b 0

:error
echo [ERROR] Build failed!
pause
exit /b 1
