# shl
SHell Language, an alternative for shell scripting.

- Build a pipeline with `proc()` and execute with `exec()`
```
# count numbers containing the digit 5
pipeline := proc("seq", 1, 100) | proc("grep", 5) | proc("wc", "-l");

result := exec(pipeline);
println("Matching numbers: ", exec::stdout_trim(result));
```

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

println(fmt("{} services running", array::size(services)));

if (array::contains(services, "iwd.service", "systemd-resolved.service")) {
    println("Wireless and DNS services are running");
}

println(fmt("Running services ({}):\n{}", array::size(services), str::join(services, "\n")));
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

Or to use `clang` explicitly:

```
meson setup build --native-file meson/clang.ini -Dbuildtype=release
```

# Tests
```
meson test -C build
```
