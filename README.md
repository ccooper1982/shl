# shl
SHell Language, an alternative for shell scripting:

- A programmer friendly shell scripting language
- No memory management
- No configuration or virtual environment
- Integrated knowledge of pipes and processes
- Type safety
 
```
#!/usr/bin/env shl

names := ["Charlie", "Alice", "Bob", "Alice"];

input := str::join(names, "\n") + "\n";
pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

# Docs
[Documentation](https://ccooper1982.github.io/shl/) with install, build and run instructions, including examples.

# Examples
See [example](examples/) scripts:

- [Basic language syntax](examples/basics.shl)
- [String manipulation](examples/strings.shl)
- [Array operations](examples/arrays.shl)
- [Processes and pipelines](examples/pipelines.shl)
- [Find file](examples/find_file.shl)

# Install and Run
Prebuilt binaries are available for Linux x86-64 with glibc 2.38 or newer.

Download the latest version from [GitHub Releases](https://github.com/ccooper1982/shl/releases/latest).

shl can also be built from source using Meson and a compatible C++23 toolchain.

- [Install Guide](https://ccooper1982.github.io/shl/getting_started/install/)

Once installed, run a script using:

```bash
shl example.shl
```

- [Running Guide](https://ccooper1982.github.io/shl/getting_started/running/)


# Build
Building requires a C++ compiler with C++23 support and other tools.

- [Build Guide](https://ccooper1982.github.io/shl/getting_started/install/#building-from-source)

# Use of AI
The development of `shl` is AI-assisted, not AI-driven.

ChatGPT has been used throughout development to assist with:

- Tree-Sitter grammar
- Discussing shl's design, syntax and semantics
- Reviewing implementation and architectural decisions (i.e. code review)
- Identifying potential bugs and edge cases
- Generating test cases, example scripts and the documentation

The language design, architectural direction and implementation remain human-led. AI-generated suggestions and code are reviewed before being incorporated into the project.

AI is used as a collaborative development tool, not as a substitute for understanding the codebase.

# License

shl is licensed under the [MIT License](LICENSE).
