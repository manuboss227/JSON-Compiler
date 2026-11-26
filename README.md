# JSONC Compiler

A multi-phase compiler written in C that treats **JSON as its source language**.
It reads a JSON document, checks it, lowers it through several intermediate
representations, optimizes it, and emits a C program that rebuilds and prints
the same value.

## Pipeline

    JSON text
      -> Lexer (Flex)            tokens, line/column tracking, string unescaping
      -> Parser (Bison)          grammar actions build the AST
      -> Semantic analysis       duplicate-key detection
      -> Symbol table            name / scope / type for every key
      -> Typed IR                typed tree with validation
      -> Three-address code      real instruction list (TAC)
      -> Control flow graph      basic blocks built from the TAC
      -> Optimizer               merge constants, remove dead code, renumber
      -> Code generator          C source from the OPTIMIZED TAC
      -> Runtime library         builds, prints and frees the value

JSON has no branches or loops, so the CFG is always a straight chain of
blocks (one per container body, linked by enter/return edges).

## Requirements

- gcc
- flex
- bison

On Ubuntu/Debian: `sudo apt install gcc flex bison make`

## Build and run

    make                                # builds ./jsonc_compiler
    ./jsonc_compiler input.json         # writes generated.c
    ./jsonc_compiler input.json -o out.c
    echo '{"a":1}' | ./jsonc_compiler   # reads stdin when no file is given
    make run FILE=tests/valid4_duplicates.json   # compile, build and run result
    make test                           # run the test suite
    make clean

## Quick start

`sample.json` is ready to compile. A prebuilt `jsonc_compiler` for Linux
(x86-64) is included; on Windows or macOS build it yourself with `make`
(on Windows use WSL, or MSYS2 with gcc, flex and bison).

    ./jsonc_compiler sample.json

## Example

Input:

    {"a": 1}

TAC produced:

     0: t0 = OBJECT
     1: t1 = NUMBER 1
     2: t0["a"] = t1

The generated program prints:

    {
      "a": 1
    }

## Project layout

    frontend/    lexer.l, parser.y, ast.c/.h       (see frontend/README.md)
    middleend/   semantic, symbol table, ir, tac, cfg, optimizer
                                                   (see middleend/README.md)
    backend/     codegen.c, runtime.c/.h           (see backend/README.md)
    tests/       JSON inputs and run_tests.sh      (see tests/README.md)
    Makefile

## What the compiler reports

For valid input it prints, in order: syntax and semantic results, the symbol
table, the AST, the typed IR, the TAC, the CFG, the optimization report
(including `Semantics preserved: yes`), and then the generated C file name.

Invalid input is rejected with a message such as:

    Syntax error at line 1, column 9: ...
    Lexical error at line 1, column 7: unexpected character '@'
    Semantic error: duplicate key 'a'

## Known limitations

- `\uXXXX` escapes are not decoded (they pass through as literal text).
- The CFG is a chain because the language has no control flow.
- Numbers are stored as C `double`, so precision follows IEEE 754.
