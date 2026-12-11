# shl
SHell Language, an alternative for shell scripting.

- Build a pipeline with `proc()` and execute with `exec()`
- Get running services, splitting the result into an array

```
fn get_running_services() -> str[]
{
  pipeline := proc("systemctl", "list-units", "--type=service", "--state=running", "--no-legend", "--no-pager", "--plain")
            | proc("awk", "{print $1}");

  result := exec(pipeline);
  return str::split(exec::stdout_trim(result), "\n");
}

services := get_running_services();

println(fmt("Running services ({}):\n{}", array::size(services), str::join(services, "\n")));

if (array::contains(services, "iwd.service", "systemd-resolved.service")) {
    println("Wireless and DNS services are running");
}
```

- Recursive filename search (alternative to invoking a pipeline)
```
assert (arg_count() == 2, "Usage: find_file <directory> <filename>");

dir := arg_str(0);
name := arg_str(1);

find_file(dir, name);

fn find_file(dir: str, name: str)
{
    for (path in path::list(dir, true))
    {
        if (path::is_dir(path)) {
            find_file(path, name);
        }
        else if (path::is_file(path))
        {
            parts := str::split(path, "/");

            if (parts[-1] == name) {
                println(path);
            }
        }
    }
}
```

# Aim
- A programmer friendly scripting language
- No memory management
- No configuration or virtual environment
- Integrated knowledge of pipes and processes
- Type safety


# Build
```
cd grammar && tree-sitter generate
cd ..
meson setup build -Dbuildtype=release
meson compile -C build
```

To use `clang` explicitly:

```
meson setup build --native-file meson/clang.ini -Dbuildtype=release
```

# Tests
```
meson test -C build
```
