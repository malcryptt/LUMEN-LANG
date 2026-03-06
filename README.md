# Lumen
A complete dynamically-typed programming language implemented from scratch in C++. 

Lumen features a hand-written Lexer and recursive-descent Parser producing a Typed AST. It executes via a 32-bit Register VM using Computed Gotos (GCC/Clang inline extensions) coupled with a Mark-and-Sweep Garbage Collector.

## Features
* Variables, Expressions, and Scopes
* First-class Functions, Closures, and Upvalues
* Classes and Inheritance (WIP bindings)
* Memory Management (GC)
* Standard Library natively bound in C++
* Embedding C++ API `lumen.h`
* Basic JSON-RPC LSP Server Framework

## Build
```bash
mkdir build && cd build
cmake ..
make -j4
```

## Usage
Run the REPL:
```bash
./build/lumen repl
```

Execute a Script:
```bash
./build/lumen -e "let x = 10; print(x);"
./build/lumen script.lm
```

## IDE Integration
A minimal shell VS Code extension manifests under `vscode-extension/` designed to map connection handlers to the compiled LSP JSON-RPC engine.
