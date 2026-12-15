# shl
SHell Language, an alternative for shell scripting.

- Build a pipeline with `proc()` and execute with `exec()`
- Get running services, splitting the result into an array

```
fn get_running_services() -> str[]
{
  pipeline := proc("systemctl", "list-units", "--type=service", "--state=running", "--no-legend", "--no-pager", "--plain")
            | proc("awk", "{print $1}");

  result := exec(pipeline, true);
  return str::split(exec::stdout(result), "\n");
}

services := get_running_services();

println(fmt("Running services ({}):\n{}", array::size(services),
                                          str::join(services, "\n")));

if (array::contains(services, "iwd.service", "systemd-resolved.service")) {
  println("Wireless and DNS services are running");
}
```

- Recursive filename search (alternative to invoking a pipeline)
```
assert (arg_count() == 2, "Usage: find_file <directory> <filename>");

dir := arg_str(0);
name := arg_str(1);
count := 0;

find_file(dir, name);

println("Searched ", count, " files");

fn find_file(dir: str, name: str)
{
  for (path in path::list(dir, true))
  {
    if (path::is_dir(path)) {
      find_file(path, name);
    }
    else if (path::is_file(path))
    {
      ++count;
      if (path::filename(path) == name) {
        println(path);
      }
    }
  }
}
```

# Examples
See [examples](examples/) scripts:

- [Basic language syntax](examples/basics.shl)
- [String manipulation](examples/strings.shl)
- [Array operations](examples/arrays.shl)
- [Processes and pipelines](examples/pipelines.shl)
- [Find file](examples/find_file.shl)

# Aims
- A programmer friendly scripting language
- No memory management
- No configuration or virtual environment
- Integrated knowledge of pipes and processes
- Type safety

# Build

## Prerequisites
The following tools are required to build `shl`:

- A C++23-compatible compiler (`clang v23.1` is used during dev)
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
