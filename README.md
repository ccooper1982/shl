# shl
SHell Language, an alternative for shell scripting.

```
# Count numbers containing the digit 5
pipeline := proc("seq", 1, 100)
          | proc("grep", 5)
          | proc("wc", "-l");

result := exec(pipeline);
println("Matching numbers: ", exec::stdout_trim(result));

# Generate a random number between 1 and 100
result = exec(proc("shuf", "-i", "1-100", "-n", 1));
number := to_int(exec::stdout_trim(result));

if (number > 50) {
    println(number, " - You win!");
}
else {
    println(number, " - Better luck next time!");
}
```

```
fn is_svc_running(name: str) -> bool
{
    result := exec(proc("systemctl", "show", name, "-p", "SubState", "--value"));
    return exec::stdout_trim(result) == "running";
}

println(is_svc_running("iwd"));
println(is_svc_running("sshd"));
```

# Aim
- A programmer friendly scripting language
- No config files or virtual environment
- Integrated knowledge of pipes and processes
- No memory management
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
