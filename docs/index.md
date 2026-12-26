# shl - Shell Scripting Language

**shl is a statically typed scripting language designed for shell scripting and system automation.**

It combines the simplicity of shell scripting with the structure, type safety and familiar syntax of modern programming languages.

## Why shl?

Traditional shell scripting is powerful, but scripts can become difficult to read, maintain and debug as they grow.

shl aims to provide a straightforward alternative without introducing the complexity of a general-purpose programming language.

Its design focuses on:

- Simple, readable and predictable syntax
- Static typing with type inference
- Straightforward interaction with external processes and pipelines
- Built-in functionality for strings, arrays and filesystem operations
- Clear compile-time and runtime diagnostics

## Quick Example

This script passes an array of names through a pipeline of external processes, sorting the names and removing duplicates.

```shl
#!/usr/bin/env shl

names := ["Charlie", "Alice", "Bob", "Alice"];

input := str::join(names, "\n") + "\n";
pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);
assert(exec::success(result));

println(exec::stdout(result));
```

Output:

```text
Alice
Bob
Charlie
```

## Getting Started

- [Installation](getting_started/install.md) — Build and install shl.
- [Your first script](getting_started/first_script.md) — Learn the basics.
- [Language guide](language/types_variables.md) — Explore the syntax and features of the language.
- [Standard library](stdlib/index.md) — Discover the built-in functionality.

## Project Status

shl is currently in early development. The language and its standard library may evolve as development progresses.

The project is open source and available on [GitHub](https://github.com/ccooper1982/shl).
