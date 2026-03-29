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
let name   = "Mayor"
val frozen = [1, 2, 3]
const PI   = 3.14159

-- Functions
fn greet(name, greeting="Hello") {
    return "{greeting}, {name}!"
}

-- Classes
class User {
    fn init(name, email) {
        self.name  = name
        self.email = email
    }
    fn to_string() { return "User({self.name})" }
}

-- Async
async fn fetch_data(url) {
    let res = await http.get(url)
    return res.json()
}

-- Pattern matching
match status {
    200       -> print("OK")
    404       -> print("Not Found")
    500..=599 -> print("Server Error")
    _         -> print("Unknown")
}

-- Anonymous request via Tor
import ghost
ghost.enable()
let res = ghost.get("https://check.torproject.org/api/ip")
print(res.body)    -- {"IsTor": true}

-- Local LLM inference
import ml
let model = ml.llm.load("mistral-7b-q4.gguf")
print(model.complete("Explain JIT compilation in one sentence."))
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

Built by [mal4crypt](https://github.com/mal4crypt) -- Full-Stack Developer and AI Engineer.

---

*Written by mal4crypt*
