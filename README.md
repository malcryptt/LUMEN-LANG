# Lumen

Lumen is a modern, high-performance, dynamic scripting language featuring a custom bytecode VM, Advanced Tiering JIT Compilation (x86_64), and a robust C++ standard library ecosystem built natively into its architecture. It's designed for cybersecurity research, performance-intensive tasks, and modern web integrations.

## Architecture (v3.0 Extended)

*   **Bytecode VM**: A flat-register file, fast-dispatch virtual machine utilizing computed gotos for maximum interpreter speed. Supports full **Tail Call Optimization (TCO)** for infinite recursion at native speeds.
*   **Tiered JIT Compiler**: After functions reach a certain "hotness" threshold, a multi-pass JIT compiler converts Lumen bytecode to SSA IR, optimizes it, and emits native x86_64 machine code.
    *   **Advanced Optimizations**: Constant folding (I64/F64), dead code elimination (DCE), and **JIT Escape Analysis** to move heap objects to the stack.
*   **Lumen Flow Scheduler**: A multicore-ready **Work-Stealing Scheduler** that pulls tasks across worker threads, bypassing the limitations of a traditional Global Interpreter Lock (GIL).
*   **v3.0 Language Features**: 
    *   Syntactic sugar: pipelines `|>`, null coalesce `??`, optional chaining `?.`
    *   Module system: `import/export`, resolving via AST level graphs.
    *   Full OOP support, first class functions, and closures.

## Security & Embeddability

*   **Hardened Capability Matrix**: Fine-grained sandboxing to enable/disable specific modules (`net`, `io`, `ffi`, `sys`). Every native IO operation is gated by capability token checks.
*   **lumen::Runtime**: C++ bindings for trivial application embedding.

## Standard "Pixel" Libraries

Lumen ships with a massive native standard library tailored for systems programming and data science:

*   **Core**: Struct packing/unpacking, runtime reflection (`inspect`), fast JSON/binary serialization, IPC, and granular GC control.
*   **SIMD Intrinsics**: Native AVX2/AVX-512 acceleration for math, cryptography, and entropy-based forensics.
*   **Security & Fuzzing**: Forensics extensions, Steganography extractors, Tamper-evident Audit logging, and Sandboxed contexts.
*   **Networking & Systems**: SMTP, IMAP, SSH, generic TCP/UDP, ICMP implementations. 

## Editor Integration

### Universal Editor Support (LSP)
Lumen provides a standard **Language Server Protocol (LSP)** server, making it compatible with almost every modern code editor.
The server binary is located at: `build/lumen-analyzer`.

#### **Neovim (nvim-lspconfig)**
Add this to your `init.lua`:
```lua
local configs = require('lspconfig.configs')
configs.lumen = {
  default_config = {
    cmd = {'lumen-analyzer'},
    filetypes = {'lumen'},
    root_dir = require('lspconfig.util').root_pattern('lumen.toml', '.git'),
    settings = {},
  }
}
require('lspconfig').lumen.setup{}
```

#### **Sublime Text (LSP Package)**
1. Install the `LSP` package.
2. In `LSP Settings > Clients`, add:
```json
{
  "lumen": {
    "command": ["lumen-analyzer"],
    "enabled": true,
    "selector": "source.lumen"
  }
}
```

#### **Emacs (lsp-mode / eglot)**
Configure your LSP client to point to the `lumen-analyzer` executable for `.lm` files.

### VS Code
Lumen files (`.lm`) are fully supported:
1.  Navigate to `lumen-lang/` and run `npm install && npm run compile`.
2.  Open the folder in VS Code and press `F5` to test.
3.  Commands: `Lumen: Run` and `Lumen: Check`.

### Build System Manual Support
All editors can run Lumen via the CLI:
*   **Execute**: `lumen "$FILENAME"`
*   **Linter/Diagnostic**: `lumen -c "$FILENAME"`

## Tooling

*   **LSP Server**: Provides structural autocomplete and diagnostics via `tools/lsp/lumen-analyzer`.
*   **Tree-sitter**: A full `tree-sitter-lumen` grammar for accurate AST generation.
*   **VSCode Extension**: Native syntax highlighting mapping to `.lm` files.

## Installation

Lumen integrates deeply with the Linux ecosystem. Ensure `lumen` is in your `$PATH`.

```bash
./install.sh
```

## Usage

```lumen
#!/usr/bin/lumen
import { math, io } from "std";

fn calculate(x) {
    return x ** 2 |> math.sqrt;
}

io.write(calculate(10));
```
