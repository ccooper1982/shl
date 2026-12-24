# Processes and Pipelines

shl provides native support for executing external programs and connecting them through pipelines.

Unlike traditional shell scripting, processes and pipelines are represented as values. They can be assigned to variables, passed to functions and constructed independently of their execution.

## Defining a process

A process is defined using the `proc()` function.

```shl
command := proc("uname", "-s");
```

The first argument specifies the executable, followed by any arguments to be supplied to it.

Calling `proc()` does not execute the program. It constructs a process value describing the program and its arguments.

The process can subsequently be executed using `exec()`.

```shl
command := proc("uname", "-s");

result := exec(command, true);

println(exec::stdout(result));
```

Separating process construction from execution allows commands to be prepared and reused.

## Command arguments

Command arguments are supplied individually rather than as a single command string.

```shl
command := proc("ls", "-l", "/tmp");
```

This is equivalent to the following command in a traditional shell:

```bash
ls -l /tmp
```

Arguments can also be constructed from variables and expressions.

```shl
directory := "/tmp";

command := proc("ls", "-l", directory);
result := exec(command);

println(exec::stdout(result));
```

Arguments containing spaces are passed as individual arguments without requiring additional shell quoting.

```shl
message := "Hello, World!";

result := exec(proc("echo", message), true);

assert(exec::stdout(result) == message);
```

!!! important "No implicit shell interpretation"
    External programs are executed directly rather than through a shell. Shell constructs such as wildcard expansion, command substitution and redirection are not implicitly interpreted.

For example, the following passes the literal argument `*.cpp` to `ls`:

```shl
command := proc("ls", "*.cpp");
```

To obtain a collection of files with a particular extension, use the appropriate standard library function.

```shl
files := path::list_ext(".", ".cpp");
```

## Executing a process

The `exec()` function executes a process and captures its standard output.

```shl
result := exec(proc("echo", "Hello"));

println(exec::stdout(result));
```

Execution is synchronous. The function waits for execution to complete before returning its result.

The returned execution result provides access to the program's output and exit status.

## Execution results

The standard library provides several functions for inspecting an execution result.

| Function | Description |
| --- | --- |
| `exec::success(result)` | Determines whether execution completed with a successful exit status. |
| `exec::exit_code(result)` | Obtains the exit code. |
| `exec::stdout(result)` | Obtains the captured standard output. |

For example:

```shl
result := exec(proc("true"));

assert(exec::success(result));
assert(exec::exit_code(result) == 0);
```

A program can execute successfully at the operating system level while returning a non-zero exit code.

```shl
result := exec(proc("false"));

assert(!exec::success(result));
assert(exec::exit_code(result) == 1);
```

A non-zero exit code does not, by itself, terminate the script.

## Trimming standard output

External programs frequently terminate their output with a newline.

By default, `exec()` preserves the captured standard output.

```shl
result := exec(proc("echo", "Hello"));

assert(exec::stdout(result) == "Hello\n");
```

An optional Boolean argument instructs `exec()` to trim trailing whitespace from the captured output.

```shl
result := exec(proc("echo", "Hello"), true);

assert(exec::stdout(result) == "Hello");
```

This is particularly useful when obtaining a single value from an external program.

```shl
result := exec(proc("uname", "-s"), true);

assert(exec::success(result));

system := exec::stdout(result);

println("Operating system: ", system);
```

## Constructing pipelines

The pipeline operator (`|`) connects the standard output of one process to the standard input of another.

```shl
pipeline := proc("seq", 1, 100) | proc("wc", "-l");
```

This is equivalent to the following traditional shell pipeline:

```bash
seq 1 100 | wc -l
```

Like `proc()`, the pipeline operator constructs a value without executing the external programs.

The pipeline is executed using `exec()`.

```shl
pipeline := proc("seq", 1, 100) | proc("wc", "-l");

result := exec(pipeline, true);

assert(exec::success(result));
assert(to_int(str::trim(exec::stdout(result))) == 100);
```

## Connecting multiple processes

A pipeline can contain multiple processes.

```shl
pipeline := proc("seq", 1, 100)
          | proc("grep", "5")
          | proc("wc", "-l");

result := exec(pipeline, true);

assert(exec::success(result));

println("Matching lines: ", exec::stdout(result));
```

Each process receives the standard output of the preceding process as its standard input.

The standard output of the final process is captured by `exec()`.

Processes within a pipeline execute concurrently, allowing data to flow between them without requiring intermediate output to be stored in shl variables.

## Extending pipelines

Since pipelines are values, an existing pipeline can be extended with additional processes.

```shl
pipeline := proc("seq", 1, 100) | proc("grep", "5");

count_pipeline := pipeline | proc("wc", "-l");

result := exec(count_pipeline, true);

assert(exec::success(result));

println(exec::stdout(result));
```

This allows a pipeline to be constructed in stages rather than requiring every process to be specified in a single expression.

## Pipeline exit status

The exit status of a pipeline is determined by its final process.

```shl
pipeline := proc("false") | proc("true");

result := exec(pipeline);

assert(exec::success(result));
```

Conversely, a pipeline whose final process returns a non-zero exit code is considered unsuccessful.

```shl
pipeline := proc("true") | proc("false");

result := exec(pipeline);

assert(!exec::success(result));
```

!!! important "Pipeline success"
    A successful pipeline exit status does not necessarily indicate that every process within the pipeline completed successfully. The exit status represents the final process.

## Supplying standard input

A string can be supplied as standard input to a process or pipeline.

The input string is specified as the first argument to `exec()`.

```shl
input := "Hello, World!\n";

result := exec(input, proc("cat"));

assert(exec::success(result));
assert(exec::stdout(result) == input);
```

The input is supplied directly to the standard input of the process.

This allows data generated within a script to be processed by external programs without creating temporary files.

### Supplying input to a pipeline

When executing a pipeline, the supplied input is directed to the first process.

```shl
input := "Charlie\nAlice\nBob\nAlice\n";

pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);

assert(exec::success(result));
assert(exec::stdout(result) == "Alice\nBob\nCharlie");
```

The standard output of the final process is captured as usual.

### Execution forms

The `exec()` function supports the following forms:

| Syntax | Description |
| --- | --- |
| `exec(command)` | Execute a process or pipeline. |
| `exec(command, trim)` | Execute with optional output trimming. |
| `exec(input, command)` | Execute with supplied standard input. |
| `exec(input, command, trim)` | Execute with supplied input and optional output trimming. |

The `command` argument can be either a process or a pipeline.

The `input` argument is a string, and the `trim` argument is a Boolean.

## Standard error

Standard error is not included in the captured standard output.

External programs inherit the script's standard error stream, allowing diagnostic messages to remain visible during execution.

For example, a program may display an error message while producing no standard output.

```shl
result := exec(proc("ls", "/nonexistent-directory"));

assert(!exec::success(result));
```

The diagnostic message produced by `ls` is written to standard error rather than included in `exec::stdout(result)`.

## Checking whether a program exists

The `proc::exists()` function determines whether an executable is available.

```shl
if (proc::exists("git")) {
    result := exec(proc("git", "--version"), true);

    println(exec::stdout(result));
} else {
    println("Git is not installed.");
}
```

This is useful when a script depends on external programs that may not be installed on every system.

!!! note
    The availability of an executable does not guarantee that its execution will succeed. Other operating system errors may still prevent a program from being executed.

## Processing command output

Captured standard output can be manipulated using ordinary string and array functions.

For example, the output of a program can be split into individual lines.

```shl
result := exec(proc("seq", 1, 5), true);

assert(exec::success(result));

lines := str::split(exec::stdout(result), "\n");

for (line in lines) {
    number := to_int(line);

    println(number, " squared is ", number * number);
}
```

External programs can therefore be combined with shl's native language features without requiring a separate mechanism for processing their output.

## Practical example

The following example obtains the names of C++ source files in the current directory and passes them through an external pipeline to sort and count them.

```shl
files := path::list_ext(".", ".cpp");

input := str::join(files, "\n");

if (!array::is_empty(files)) {
    input += "\n";
}

pipeline := proc("sort") | proc("uniq") | proc("wc", "-l");

result := exec(input, pipeline, true);

assert(exec::success(result));

count := to_int(str::trim(exec::stdout(result)));

println("Found ", count, " unique C++ source filenames.");
```

This demonstrates how native filesystem functions, arrays, strings and external programs can be combined within a single script.

## Further reading

- [Operators](operators.md)
- [Error Handling](errors.md)
- [Process Functions](../stdlib/processes.md)
- [Execution Functions](../stdlib/exec.md)
- [Working with Pipelines](../examples/pipelines.md)
