# Lumen PL

[![Version](https://img.shields.io/badge/version-0.0.1-blue)](https://marketplace.visualstudio.com/items?itemName=mal4crypt.lumen-lang)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

**Lumen** is a fast, secure, multipurpose programming language built to surpass Python -- with a JIT compiler, built-in cryptography, first-class anonymity, and a complete AI/ML stack.

## What This Extension Provides

- Syntax highlighting for `.lm` files
- File icon (sun) for all `.lm`, `lumen.toml`, `lumen.lock`, `.lumenrc` files
- Auto-closing brackets, strings, and braces
- Smart indentation
- Comment toggling (`--` line comments, `--[[ ]]` block comments)
- Lumen Icons theme

## Supported Files

| File | Description |
|------|-------------|
| `*.lm` | Lumen source files |
| `lumen.toml` | Package manifest |
| `lumen.lock` | Dependency lockfile |
| `.lumenrc` | Shell configuration |

## Language Features
```lumen
-- Variables
let pi: f64 = 3.14159   -- Immutable
var score: i32 = 0     -- Mutable
const PLATFORM = "Lumen" -- Constant

-- String Interpolation (f-strings)
let greeting = f"Welcome to {PLATFORM}! Current score: {score}"

-- Pattern Matching with types
match score {
    0       -> print("Beginner")
    1..=100 -> print("Advanced")
    _       -> print("Legendary")
}

-- Functions with type hints and error handling
fn process_payment(amount: f64) -> Result {
    try {
        if (amount < 0) raise Error("Invalid amount")
        print f"Processing ${amount}..."
        return Ok(true)
    } catch Error as e {
        return Err(e.message)
    }
}

-- Call with Flow multicore scheduler
spawn(fn() {
  process_payment(100.0)
})
```

## Installation

Install the extension then install the Lumen language:
```bash
curl -fsSL https://lumen-platform-beta.vercel.app/install.sh | bash
```

## Performance

| Benchmark | Lumen | CPython | PyPy |
|-----------|-------|---------|------|
| fibonacci(35) | 0.3s | 8.2s | 0.9s |
| primes(100k) | 0.1s | 2.4s | 0.3s |
| JSON parse | 0.05s | 0.18s | 0.09s |

## Links

- Website: [lumen-platform-beta.vercel.app](https://lumen-platform-beta.vercel.app)
- GitHub: [github.com/mal4crypt/lumen](https://github.com/mal4crypt/lumen)
- Issues: [github.com/mal4crypt/lumen/issues](https://github.com/mal4crypt/lumen/issues)

## Author

Built by [mal4crypt](https://github.com/mal4crypt) -- Full-Stack Developer,Red Teamer  and AI Engineer.

---

*Written by mal4crypt*
