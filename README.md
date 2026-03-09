# Lumen

Lumen is a modern, high-performance, dynamic scripting language featuring a custom bytecode VM, Advanced Tiering JIT Compilation (x86_64), and a robust C++ standard library ecosystem built natively into its architecture. It's designed for cybersecurity research, performance-intensive tasks, and modern web integrations.

## Architecture

*   **Bytecode VM**: A flat-register file, fast-dispatch virtual machine utilizing computed gotos for maximum interpreter speed.
*   **Tiered JIT Compiler**: After functions reach a certain "hotness" threshold, a multi-pass JIT compiler converts Lumen bytecode to SSA IR, optimizes it (constant folding, dead code elimination, loop invariant code motion), and emits native x86_64 machine code via DynASM/Xbyak inspired macros.
*   **v2.0 Language Features**: 
    *   Syntactic sugar: pipelines `|>`, null coalesce `??`, optional chaining `?.`
    *   Module system: `import/export`, resolving via AST level graphs.
    *   Full OOP support, first class functions, and closures.
*   **Security & Embeddability**: 
    *   Built-in capabilities matrix to enable/disable specific modules (`net`, `io`, `ffi`).
    *   `lumen::Runtime` C++ bindings for trivial application embedding.

## Standard "Pixel" Libraries

Lumen ships with a massive native standard library specifically tailored for the modern hacker, systems programmer, and data scientist:

*   **Core**: Struct packing/unpacking, runtime reflection (`inspect`), fast JSON/binary serialization, IPC (pipes, shared memory), timers, and granular GC control.
*   **Security & Fuzzing**: Forensics extensions (entropy calculation, carving), Steganography LSB extractors, Tamper-evident Audit logging, and Sandboxed execution context.
*   **Networking & Systems**: SMTP, IMAP, SSH, generic TCP/UDP, ICMP implementations. 
*   **Pixel Cloud-Native**: 
    *   `pixel-auth`: OAuth2 and JWT implementations
    *   `pixel-grpc`: gRPC client endpoints
    *   `pixel-graphql`: GraphQL query execution
    *   `pixel-redis`: asynchronous interaction with Redis clusters
    *   `pixel-kafka`: message streaming
    *   `pixel-s3`: S3 object manipulation
    *   `pixel-metrics`: telemetry ingestion

## Tooling

*   **LSP Server**: Provides structural autocomplete and diagnostics via `tools/lsp/lumen-analyzer`.
*   **Tree-sitter**: A full `tree-sitter-lumen` grammar is available for accurate AST generation across the web and neovim.
*   **VSCode Extension**: Native syntax highlighting mapping to `.lm` files.

## Visual Identity & Icons

Lumen source files and tools use a distinctive **Geometric Sun** icon in **Solar Gold**.

*   **Solar Gold Sun**: Centered circle with 8 rays, symbolizing "Lumen" (light).
*   **VS Code**: Automatically applied to `.lm`, `lumen.toml`, and `.lumenrc` upon extension installation. Switch to the `Lumen Icons` theme if it doesn't activate automatically.
*   **Linux (Nautilus/Dolphin)**: Registered via MIME type `text/x-lumen`. The `install.sh` script automates system-level icon registration.
*   **Asset Location**: Master SVGs and variants (Dark, Light, Monochrome) are located in `assets/icons/`.

## Installation

To install Lumen with a single command:

```bash
./install.sh
```

Or manually:

```bash
mkdir build && cd build && cmake .. && make -j$(nproc)
```

To run tests and the fuzzer (requires Clang):
```bash
./build/test_conformance
./build/lumen_fuzzer
```

## Usage

```lumen
import { net, math } from "std";

fn calculate(x) {
    return x ** 2 |> math.sqrt;
}

print(calculate(10));
```
