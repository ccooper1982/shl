# shl
SHell Language, an alternative for shell scripting.

- Runtime checks with `assert()`
- Build a process pipeline and execute
- Split stdout into an array

```
#!/usr/bin/env shl

assert(proc::exists("systemctl"), "systemctl required");

pipeline := proc("systemctl", "list-units", "--type=service",
                 "--state=running", "--no-legend", "--plain")
          | proc("awk", "{print $1}");

result := exec(pipeline, true);
assert(exec::success(result));

services := str::split(exec::stdout(result), "\n");

println("Running services: ", array::size(services));

for (service in services) {
    println("  ", service);
}
```

- Check command line arguments
- Basic file search by extension
- Write result to file
```
#!/usr/bin/env shl

assert(arg_count() == 1, "Usage: list_sources <directory>");

files := path::list_ext(arg_str(0), ".cpp", true);

for (file in files) {
    println(file);
}

println("Found ", array::size(files), " C++ source files");

assert(file::write("sources.txt", str::join(files, "\n")));
```

# Examples
See [example](examples/) scripts:

- [Basic language syntax](examples/basics.shl)
- [String manipulation](examples/strings.shl)
- [Array operations](examples/arrays.shl)
- [Processes and pipelines](examples/pipelines.shl)
- [Find file](examples/find_file.shl)

# Aims
- A programmer friendly shell scripting language
- No memory management
- No configuration or virtual environment
- Integrated knowledge of pipes and processes
- Type safety

# Build

## Prerequisites
The following tools are required to build `shl`:

- A C++23-compatible compiler (developed with `clang v23.1`)
- Meson
- Ninja
- Tree-sitter CLI
- Git

>[!NOTE]
> For Arch users, the required build tools can be installed with:
>
> `sudo pacman -S meson ninja tree-sitter-cli git`
>
> Install `clang` or `gcc` as appropriate.

## Configure and Compile

From the root of the repository:

```bash
cd grammar
tree-sitter generate
cd ..

meson setup build --buildtype=release
meson compile -C build
```

## Tests
To run the automated test suite:

```bash
meson test -C build --print-errorlogs
```

# Run 
`shl` is not installed and there's no release yet, but you can run either:

- From `build` dir:
```bash
./build/shl examples/basics.shl
```

- Temporarily add to `PATH`:
```bash
export PATH="$PWD/build:$PATH"
./examples/basics.shl
```

# Use of AI
The development of `shl` is AI-assisted, not AI-driven.

ChatGPT has been used throughout development to assist with:

- Discussing language design, syntax and semantics
- Reviewing implementation and architectural decisions
- Exploring modern C++ techniques and standard library facilities
- Identifying potential bugs and edge cases
- Generating test cases, example scripts and the imminent documentation

The language design, architectural direction and implementation remain human-led. AI-generated suggestions and code are reviewed before being incorporated into the project.

AI is used as a collaborative development tool, not as a substitute for understanding the codebase.
