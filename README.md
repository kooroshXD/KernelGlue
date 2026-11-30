# KernelGlue

**Simple as C. Powerful as Assembly.**

KernelGlue (KG) is an experimental systems programming language designed to provide a simple syntax while keeping low-level programming in mind.

The compiler is written in C and currently transpiles KernelGlue source files into C code, which can then be compiled with a C compiler.

## Project Status

**Version:** 0.5.0  
**Status:** Experimental

KernelGlue is under active development. Syntax, compiler behavior, and library APIs may change in future versions.

## Current Features

- C-based compiler
- Transpilation from `.glue` source files to C
- Arithmetic expressions and operator precedence
- Functions and multiple return values
- Conditional statements and loops
- Semantic analysis
- Terminal, math, string, memory, and vector library foundations
- Example programs

Some library components and language features are still incomplete.

## Project Structure

```text
KernelGlue/
├── compiler/
│   ├── include/
│   └── src/
├── runtime/
│   ├── include/
│   └── src/
├── libraries/
├── examples/
├── test/
├── build.bat
└── CMakeLists.txt
```

## Getting Started

### Requirements

- Windows
- GCC-compatible C compiler, such as MinGW-w64
- A configured compiler toolchain available through your system PATH

### Build

Run the build script from the project directory:

```bat
build.bat
```

The script builds the KernelGlue compiler, transpiles a source file, and compiles the generated C program.

## Example

```glue
terminal.log("Hello, KernelGlue!\n");
```

See the `examples/` directory for additional programs.

## License

KernelGlue is licensed under the Apache License 2.0.

See the `LICENSE` file for the full license text and `NOTICE` for attribution information.

## Author

Created and developed by Koorosh Hasanzadeh.

## Contributing

Contributions, suggestions, and bug reports are welcome. Please keep in mind that KernelGlue is experimental and its interfaces may change.

mde by ai