# Running Scripts

shl supports executing scripts from files or reading source code directly from standard input (stdin).

Before running a script, ensure that shl has been installed and is available in your `PATH`.

See [Installation](install.md) for installation instructions.

## Executing a script file

A script can be executed by supplying its path to shl.

```bash
shl example.shl
```

Both relative and absolute paths are supported.

```bash
shl ./scripts/example.shl
shl /home/user/scripts/example.shl
```

The script is parsed and semantically validated before execution begins.

If syntax or semantic errors are detected, the script is not executed.

## Executable scripts

A shl script can be executed directly by including a shebang at the beginning of the file.

For example, `hello.shl`:

```shl
#!/usr/bin/env shl

println("Hello, World!");
```

Make the script executable:

```bash
chmod +x hello.shl
```

The script can then be executed directly:

```bash
./hello.shl
```

The shebang instructs the operating system to locate and use shl as the script interpreter.

## Command-line arguments

Arguments supplied after the script path are made available to the script.

```bash
shl example.shl Alice 25
```

Arguments can be accessed using the following standard library functions:

| Function | Description |
| --- | --- |
| `arg_count()` | Returns the number of arguments. |
| `arg_str(index)` | Returns an argument as a string. |
| `arg_int(index)` | Returns an argument as an integer. |
| `arg_dec(index)` | Returns an argument as a decimal. |
| `arg_bool(index)` | Returns an argument as a Boolean. |

Argument indices start at zero. The script path itself is not included in the argument list.

For example:

```shl
#!/usr/bin/env shl

assert(arg_count() == 2, "Expected a name and age");

name := arg_str(0);
age := arg_int(1);

println(name, " is ", age, " years old.");
```

Executing the script:

```bash
shl example.shl Alice 25
```

Produces:

```text
Alice is 25 years old.
```

Accessing an argument that does not exist, or converting an argument to an incompatible type, results in a runtime error.

## Reading scripts from stdin

A single hyphen (`-`) can be supplied instead of a script path to instruct shl to read source code from standard input.

```bash
echo 'println("Hello, World!");' | shl -
```

Output:

```text
Hello, World!
```

shl reads the complete source until the end of input (EOF) before parsing, validating and executing the script.

If an error occurs whilst reading stdin, execution does not proceed.

### Passing arguments

Command-line arguments can also be supplied when reading a script from stdin.

Arguments following `-` are treated as script arguments.

```bash
echo 'println("Hello, ", arg_str(0));' | shl - Alice
```

Output:

```text
Hello, Alice
```

### Input redirection

A script file can also be supplied through input redirection:

```bash
shl - < example.shl
```

In this case, shl reads the source from stdin rather than opening the script file directly.

### Heredocs

A heredoc allows a multiline shl script to be embedded within a conventional shell script or entered directly into a compatible shell.

```bash
shl - <<'EOF'
names := ["Alice", "Bob", "Charlie"];

for (name in names) {
    println("Hello, ", name);
}
EOF
```

Output:

```text
Hello, Alice
Hello, Bob
Hello, Charlie
```

!!! tip
    Quote the heredoc delimiter, as shown with `'EOF'`, to prevent the surrounding shell from performing variable expansion or command substitution on the shl source code.

Arguments can also be supplied:

```bash
shl - Alice <<'EOF'
assert(arg_count() == 1);

println("Hello, ", arg_str(0));
EOF
```

### Standard input limitations

When reading source code from stdin, the input stream is consumed before the script begins execution.

Consequently, functions such as `prompt()` cannot obtain additional input from the same stream once it has reached EOF.

If a script requires interactive user input, execute it from a file instead.

Reading scripts from stdin does not provide an interactive interpreter or REPL. The complete source must be supplied before execution begins.

## Exit status

When shl terminates, it returns an exit status to the calling process.

| Exit status | Meaning |
| --- | --- |
| `0` | Successful execution |
| `1` | Internal shl error |
| `2` | User error, such as a syntax, semantic or runtime error |

These are the exit statuses returned by shl itself.

A script can explicitly terminate with a custom exit status using the `exit()` function.

```shl
if (arg_count() == 0) {
    println("Expected at least one argument");
    exit(1);
}
```

In Bash and other compatible shells, the exit status of the preceding command can be accessed using `$?`.

```bash
shl example.shl
echo $?
```

See [Errors and Error Handling](../language/errors.md) for further information.

## Running with elevated privileges

Running shl as root is currently not supported.

This restriction is intentional during the early stages of development.

Scripts should be executed using a regular user account.

## Next steps

See [Your First Script](first_script.md) for an introduction to writing shl scripts.
