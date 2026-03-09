# Lumen 🔆

A complete programming language — built from scratch in C++.

> Written by mal4crypt

---

## What is Lumen?

Lumen is a scripting language you can learn in an afternoon and embed inside
any C++ application. It looks like this:

```lumen
let name = "Mayor"
print("Hello, {name}!")

fn greet(person) {
    return "Welcome, {person}!"
}

print(greet("world"))   -- Welcome, world!
```

If you have ever written Python, JavaScript, or Lua — Lumen will feel familiar.
If you have never written code before, Lumen is a clean place to start.

Under the hood it is a serious piece of engineering: hand-written lexer,
recursive-descent parser, typed AST, 32-bit register VM with computed-goto
dispatch, and a mark-and-sweep garbage collector — all in C++. But you do not
need to know any of that to use it.

---

## Who is Lumen for?

| You are...                                      | Lumen gives you...                              |
|-------------------------------------------------|-------------------------------------------------|
| A beginner learning to code                     | A clean, readable language with fast feedback   |
| A C++ developer who wants a scripting layer     | An embeddable runtime with a one-header C++ API |
| Building a game engine                          | A Lua-style behavior scripting system           |
| Building a tool that needs user-extensible logic| Hot-reloadable `.lm` script files               |
| A DSL author                                    | A full runtime to build your vocabulary on top  |

---

## Installation

### Requirements

You need two things installed on your computer:

- **CMake** (version 3.22 or newer) — the build tool
- **A C++ compiler** — either GCC or Clang (any recent version)

**On Ubuntu / Debian Linux:**
```bash
sudo apt update
sudo apt install cmake build-essential
```

**On macOS (with Homebrew):**
```bash
brew install cmake
```

**On Windows:**
Install [CMake](https://cmake.org/download/) and
[Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/).

---

### Build Lumen

Copy and paste these four commands into your terminal:

```bash
git clone https://github.com/mal4crypt/lumen.git
cd lumen
mkdir build && cd build
cmake ..
make -j4
```

When it finishes you will have a file called `lumen` inside the `build/` folder.
That is your interpreter. You are ready.

---

## Your First Program

Create a file called `hello.lm` anywhere on your computer and paste this in:

```lumen
let name = "world"
print("Hello, {name}!")
```

Run it:

```bash
./build/lumen hello.lm
```

You should see:

```
Hello, world!
```

That is it. You just ran a Lumen program.

---

## Interactive Mode (REPL)

If you want to try things out without creating a file, start the interactive shell:

```bash
./build/lumen repl
```

You will see a prompt. Type any Lumen expression and press Enter to run it
immediately:

```
Lumen 0.1.0 — type 'exit' to quit
>>> let x = 10
>>> let y = 20
>>> x + y
30
>>> print("it works!")
it works!
>>> exit
```

This is great for experimenting and learning the language.

---

## Run a One-Liner

You can also run a single expression directly from the terminal without a file:

```bash
./build/lumen -e "print(2 + 2)"
```

Output:
```
4
```

---

## Language Quick Reference

### Variables
```lumen
let age    = 23
let name   = "Mayor"
let active = true
let empty  = nil
```

### String Interpolation
```lumen
let city = "Lagos"
print("I live in {city}")    -- I live in Lagos
```

### Math
```lumen
let result = (10 + 3) * 2    -- 26
let power  = 2 ** 8          -- 256  (** means "to the power of")
let rest   = 17 % 5          -- 2    (% means remainder)
```

### If / Else
```lumen
let score = 85

if score >= 90 {
    print("A")
} else if score >= 80 {
    print("B")
} else {
    print("C or below")
}
```

### Loops
```lumen
-- Count from 1 to 5
for i in 1..=5 {
    print(i)
}

-- Loop over a list
let fruits = ["apple", "banana", "mango"]
for fruit in fruits {
    print(fruit)
}

-- While loop
let n = 0
while n < 3 {
    print(n)
    n += 1
}
```

### Functions
```lumen
fn add(a, b) {
    return a + b
}

print(add(3, 4))    -- 7
```

### Lists
```lumen
let nums = [1, 2, 3, 4, 5]

nums.push(6)                                       -- add to end
nums.pop()                                         -- remove from end
nums.map(fn(x) { return x * 2 })                  -- [2, 4, 6, 8, 10]
nums.filter(fn(x) { return x > 2 })               -- [3, 4, 5]
nums.reduce(0, fn(total, x) { return total + x })  -- 15
```

### Maps (Key-Value Pairs)
```lumen
let person = {
    name: "Mayor",
    age:  23
}

print(person.name)       -- Mayor
person["city"] = "Lagos"
person.has("age")        -- true
```

### Classes
```lumen
class Dog {
    fn init(name) {
        self.name = name
    }
    fn bark() {
        print("{self.name} says woof!")
    }
}

let dog = Dog("Rex")
dog.bark()    -- Rex says woof!
```

### Error Handling
```lumen
try {
    raise Error("something went wrong")
} catch e {
    print("Caught: {e.message}")
}
```

---

## Standard Library

Lumen comes with these built-in modules:

| Module   | What it does                                      | Example                          |
|----------|---------------------------------------------------|----------------------------------|
| `io`     | Read and write files, print to terminal           | `read_file("data.txt")`          |
| `math`   | Math functions and constants                      | `math.sqrt(16)` → 4              |
| `string` | String manipulation                               | `"hello".upper()` → "HELLO"      |
| `list`   | List operations                                   | `[3,1,2].sort()` → [1,2,3]       |
| `map`    | Map operations                                    | `person.keys()`                   |
| `os`     | System info, environment variables, file paths    | `os.env("HOME")`                  |
| `json`   | Parse and generate JSON                           | `json.parse('{"x":1}')`          |
| `http`   | Make HTTP requests                                | `http.get("https://example.com")`|
| `re`     | Regular expressions                               | `re.match("\\d+", "abc123")`     |
| `path`   | File path utilities                               | `path.join("a", "b", "c.txt")`   |

---

## IDE Support (VS Code)

Lumen has a VS Code extension that gives you syntax highlighting, error
underlines, and autocompletion as you type.

**To install:**

1. Open VS Code
2. Open the `vscode-extension/` folder from this repo
3. Press `F5` to launch a test window with the extension active
4. Open any `.lm` file — the extension activates automatically

The extension connects to the Lumen LSP server (language server) running in
the background. It will:
- Underline syntax errors as you type
- Show variable types on hover
- Autocomplete variable names, function names, and keywords
- Let you jump to where a function or variable was defined (`Ctrl+Click`)

---

## Embedding Lumen in Your C++ App

If you are a C++ developer who wants to add scripting to your application,
include one header and you are done:

```cpp
#include <lumen/lumen.h>

int main() {
    lumen::VM vm;

    // Expose a C++ function to Lumen scripts
    vm.define("multiply", [](lumen::CallArgs args) {
        return lumen::Value::number(
            args[0].as_number() * args[1].as_number()
        );
    });

    // Run a Lumen script file
    vm.exec_file("game_logic.lm");

    return 0;
}
```

Your users write `.lm` scripts. Your engine runs them. No recompilation needed
when scripts change.

---

## Examples

The `examples/` folder contains ready-to-run programs:

| File                  | What it does                              |
|-----------------------|-------------------------------------------|
| `fibonacci.lm`        | Classic Fibonacci sequence                |
| `fizzbuzz.lm`         | FizzBuzz in Lumen                         |
| `mandelbrot.lm`       | ASCII Mandelbrot set renderer             |
| `http_server.lm`      | Simple HTTP server using the http module  |

Run any of them:
```bash
./build/lumen examples/fibonacci.lm
```

---

## Project Structure

```
lumen/
├── src/
│   ├── lexer/        -- Tokenizes source code into words/symbols
│   ├── parser/       -- Builds a syntax tree from tokens
│   ├── resolver/     -- Resolves variable scopes and closures
│   ├── compiler/     -- Compiles syntax tree to bytecode
│   ├── vm/           -- Executes bytecode (the engine)
│   ├── stdlib/       -- Built-in modules (io, math, http, etc.)
│   ├── repl/         -- Interactive shell
│   └── lsp/          -- Language server (IDE integration)
├── vscode-extension/ -- VS Code plugin
├── examples/         -- Sample Lumen programs
├── tests/            -- Automated tests
│   └── conformance/  -- One .lm file per language feature
└── README.md
```

---

## Troubleshooting

**"cmake: command not found"**
→ CMake is not installed. Follow the Installation section above.

**"make: command not found"**
→ Build tools are not installed. On Ubuntu run `sudo apt install build-essential`.

**"./build/lumen: No such file or directory"**
→ The build did not complete. Check for red error messages during the `make` step.

**Script runs but prints nothing**
→ Make sure you are calling `print()`. Lumen does not auto-print expressions
  outside the REPL.

**VS Code extension not activating**
→ Make sure the file you opened ends in `.lm`. The extension only activates on
  Lumen files.

---

## License

MIT — free to use, modify, and distribute.

---

*Written by mal4crypt*
