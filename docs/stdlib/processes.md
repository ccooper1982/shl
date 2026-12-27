# Process Functions

The standard library provides functions for constructing process values and determining whether external executables are available.

A process value describes an external command and its arguments. Constructing a process does not execute the command.

Process values can be stored in variables, passed to functions, executed individually or combined into pipelines using the `|` operator.

See [Processes and Pipelines](../language/pipelines.md) for further information.

## Function overview

| Function | Description |
| --- | --- |
| [`proc()`](#proc) | Constructs a process value. |
| [`proc::exists()`](#procexists) | Determines whether an executable is available. |

## proc()

```text
proc(executable: str, args: (str | int | dec | bool)...) -> process
```

Constructs a process value describing an external command and its arguments.

At least one argument, identifying the executable, is required.

**Parameters**

| Parameter | Description |
| --- | --- |
| `executable` | The executable name or filesystem path. Cannot be empty. |
| `args` | Zero or more command-line arguments of type str, int, dec or bool. Non-string arguments are converted to strings. |

**Return value**

Returns a process value containing the executable name and its arguments.

The executable is not started when the process value is constructed.

**Behaviour**

- Arguments are stored in the order supplied.
- Each supplied argument becomes a separate command-line argument.
- Non-string arguments are converted to strings.
- The existence of the executable is not checked during construction.
- Shell expansion and interpretation are not performed.

The executable is resolved when the process is executed. Executable names without a directory separator are searched for using the operating system's executable search mechanism.

Explicit relative and absolute executable paths are also supported.

**Error behaviour**

An empty executable name results in a runtime error.

Supplying an unsupported argument type results in a semantic error.

The existence of the executable is not checked during construction. An executable that does not exist can still be used to construct a valid process value.

Failure to locate or start the executable is reported when `exec()` is called.

**Examples**

Constructing a process without arguments:

```shl
command := proc("pwd");
```

Constructing a process with arguments:

```shl
command := proc("ls", "-l", "/tmp");
```

Using an absolute executable path:

```shl
command := proc("/usr/bin/uname", "-a");
```

Using a relative executable path:

```shl
command := proc("./my-program", "--verbose");
```

Passing numeric arguments:

```shl
command := proc("seq", 1, 10);
```

The numeric arguments are converted to strings before being passed to the executable.

Passing variables as arguments:

```shl
directory := "/tmp";

command := proc("ls", "-l", directory);
```

Executing a process:

```shl
command := proc("uname", "-s");

result := exec(command, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

### Argument handling

Unlike traditional shell commands, arguments supplied to `proc()` are passed individually to the executable.

For example:

```shl
filename := "my report.txt";

command := proc("cat", filename);
```

The filename is passed as a single argument, despite containing a space.

Additional shell quoting is not required.

Similarly, shell metacharacters are not interpreted:

```shl
command := proc("echo", "Hello > output.txt");
```

Executing this process prints the supplied string rather than redirecting output to a file.

The following shell features are not automatically applied to process arguments:

- Filename wildcard expansion, such as `*.txt`.
- Environment variable expansion, such as `$HOME`.
- Home directory expansion using `~`.
- Command substitution.
- Shell redirection.

Use shl's standard library functions to perform these operations explicitly where required.

For example, constructing a path within the home directory:

```shl
directory := home() + "/Documents";

command := proc("ls", directory);
```

!!! important "Separate arguments"
    Supply each command-line argument separately.

    ```shl
    command := proc("ls", "-l", "/tmp");
    ```

    The following is **not** equivalent:

    ```shl
    command := proc("ls -l /tmp");
    ```

    The latter describes an executable whose name is `"ls -l /tmp"`.

### Supported argument types

Process arguments must be scalar values of type `str`, `int`, `dec` or `bool`.

Non-string arguments are converted to strings when the process value is constructed.

```shl
command := proc("echo", "Count:", 42, "Enabled:", true);
```

Arrays, process values, pipelines and execution results are not accepted as command-line arguments.

Supplying an unsupported argument type results in a semantic error.

Arrays are not implicitly expanded into individual command-line arguments.

### Constructing pipelines

Process values can be combined using the pipeline operator.

```shl
producer := proc("seq", 1, 100);
consumer := proc("wc", "-l");

pipeline := producer | consumer;
```

Constructing the pipeline does not start either process.

The pipeline can subsequently be executed using `exec()`:

```shl
result := exec(pipeline, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

Output:

```text
100
```

Pipelines can contain more than two processes:

```shl
pipeline := proc("seq", 1, 100)
          | proc("head", "-n", 10)
          | proc("wc", "-l");
```

See [Execution Functions](exec.md) for information about executing processes and pipelines.

### Reusing process values

A process value can be executed multiple times.

```shl
command := proc("uname", "-s");

first := exec(command, true);

assert(error_code() == 0, error_message());
assert(exec::success(first));

second := exec(command, true);

assert(error_code() == 0, error_message());
assert(exec::success(second));

println(exec::stdout(first));
println(exec::stdout(second));
```

Each call to `exec()` starts a new execution of the described command.

## proc::exists()

```text
proc::exists(name: str) -> bool
```

Determines whether an external executable is available.

**Parameters**

| Parameter | Description |
| --- | --- |
| `name` | The executable name or filesystem path to inspect. |

**Return value**

Returns `true` if a matching regular file with executable access is found.

Otherwise, returns `false`.

**Behaviour**

If the supplied name contains a directory separator (`/`), it is treated as an explicit filesystem path.

Otherwise, the directories specified by the `PATH` environment variable are searched.

- Regular files with executable access are accepted.
- Directories are not accepted.
- Symbolic links referring to executable regular files may be accepted.
- An empty executable name returns `false`.
- If `PATH` is not defined, searching by executable name returns `false`.
- Home directory expansion is not performed.

The function does not execute the supplied command.

**Error behaviour**

This function does not modify the current error code.

Filesystem inspection and access failures are treated as unsuccessful executable checks.

A return value of `true` does not guarantee that the executable can be started successfully. Other conditions, such as an invalid executable format or missing dependencies, may prevent execution.

**Examples**

Checking whether an executable is available:

```shl
if (proc::exists("git")) {
    println("Git is available.");
} else {
    println("Git is not available.");
}
```

Checking an absolute executable path:

```shl
if (proc::exists("/usr/bin/env")) {
    println("Executable found.");
}
```

Checking a relative executable path:

```shl
if (proc::exists("./my-program")) {
    println("Program is available.");
}
```

Validating a required external dependency:

```shl
assert(proc::exists("sort"), "The sort command is required");
```

Checking several external dependencies:

```shl
required := ["sort", "uniq", "wc"];

for (command in required) {
    assert(
        proc::exists(command),
        "Required executable not found: " + command
    );
}
```

!!! note
    `proc::exists()` checks external executable files. It does not recognise shell aliases, shell functions or commands implemented exclusively as shell built-ins.

## Practical examples

### Checking external dependencies

Scripts that rely on external commands can check their availability before performing any work.

```shl
#!/usr/bin/env shl

required := ["sort", "uniq"];

for (command in required) {
    if (!proc::exists(command)) {
        println("Missing required executable: ", command);
        exit(1);
    }
}

input := "Charlie\nAlice\nBob\nAlice\n";

pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

Output:

```text
Alice
Bob
Charlie
```

### Constructing a process from script arguments

The following script accepts a filename and counts the number of newline characters it contains using the external `wc` command.

```shl
#!/usr/bin/env shl

assert(arg_count() == 1, "Expected a filename");
assert(proc::exists("wc"), "The wc command is required");

filename := arg_str(0);

assert(path::is_file(filename), "Not a regular file");

command := proc("wc", "-l", "--", filename);

result := exec(command, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

Filenames containing spaces are passed as individual arguments without requiring additional quoting within the script.

The `--` argument prevents the filename from being interpreted as a command-line option by `wc`.

### Returning a process from a function

User-defined functions can construct and return process values without executing them.

```shl
#!/usr/bin/env shl

fn list_directory(directory: str) -> process
{
    return proc("ls", "-l", "--", directory);
}

assert(proc::exists("ls"), "The ls command is required");

command := list_directory("/tmp");

result := exec(command, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

This separates command construction from command execution.

## Further reading

- [Execution Functions](exec.md)
- [Processes and Pipelines](../language/pipelines.md)
- [Path Functions](paths.md)
- [Error Handling](../language/errors.md)
- [Working with Pipelines](../examples/pipelines.md)
