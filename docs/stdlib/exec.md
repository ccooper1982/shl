# Execution

The execution functions are used to execute processes and pipelines, capture their standard output and inspect their exit codes.

Processes and pipelines describe what to execute. Calling `exec()` performs the actual execution.

## exec

**Signatures**

```text
exec(command: process | pipeline) -> exec_result
exec(command: process | pipeline, trim: bool) -> exec_result
exec(input: str, command: process | pipeline) -> exec_result
exec(input: str, command: process | pipeline, trim: bool) -> exec_result
```

Executes a process or pipeline and returns its execution result.

**Parameters**

| Parameter | Description |
|---|---|
| `command` | The process or pipeline to execute. |
| `input` | Optional string supplied to standard input. Defaults to an empty string. |
| `trim` | Whether to remove trailing whitespace from the captured standard output. Defaults to `false`. |

**Execution behaviour**

- Execution is synchronous. The function waits for the processes to complete.
- Input is supplied to the standard input of the first process.
- Standard output is captured from the final process.
- Standard error is inherited and is not captured.
- The exit code is taken from the final process.
- When no input is supplied, standard input is closed without writing any data.

Processes and pipelines can be executed multiple times.

**Examples**

Execute a single process:

```shl
result := exec(proc("uname", "-s"));
print(exec::stdout(result));
```

Execute a pipeline:

```shl
result := exec(proc("ls", "-1") | proc("sort"));
print(exec::stdout(result));
```

Supply input to a process:

```shl
result := exec("hello\nworld\n", proc("wc", "-l"), true);
println(exec::stdout(result));
```

Supply input to a pipeline:

```shl
input := "Charlie\nAlice\nBob\nAlice\n";
pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline);
print(exec::stdout(result));
```

**Error behaviour**

Calling `exec()` clears the previous operating system error.

If a process cannot be started, an input/output operation fails, or waiting for a process fails, an invalid execution result is returned and the operating system error is recorded.

Use `error_code()` and `error_message()` to inspect the error before accessing the execution result.

```shl
result := exec(proc("uname", "-s"));

if (error_code() != 0) {
    println("Execution failed: ", error_message());
    exit(1);
}

println(exec::stdout_trim(result));
```

Failure to create the pipes required for execution results in a runtime error.

A non-zero process exit code does not constitute an operating system error. The execution result remains valid and can be inspected normally.

## exec::success

**Signature**

```text
exec::success(result: exec_result) -> bool
```

Returns `true` if the exit code is zero, otherwise returns `false`.

For a pipeline, only the exit code of the final process is considered.

**Example**

```shl
result := exec(proc("grep", "-q", "hello", "example.txt"));

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

if (exec::success(result)) {
    println("Match found");
}
else {
    println("grep returned ", exec::exit_code(result));
}
```

**Error behaviour**

An invalid execution result results in a runtime error.

This function does not modify the operating system error.

## exec::stdout

**Signature**

```text
exec::stdout(result: exec_result) -> str
```

Returns the captured standard output of an execution result.

If trimming was enabled when calling `exec()`, trailing whitespace has already been removed.

Otherwise, the captured output is returned without modification.

**Example**

```shl
result := exec(proc("printf", "Hello\n"));
print(exec::stdout(result));
```

**Error behaviour**

An invalid execution result results in a runtime error.

This function does not modify the operating system error.

## exec::stdout_trim

**Signature**

```text
exec::stdout_trim(result: exec_result) -> str
```

Returns the captured standard output with trailing whitespace removed.

Leading whitespace is preserved.

This function does not modify the original execution result.

**Example**

```shl
result := exec(proc("uname", "-s"));
system := exec::stdout_trim(result);

println("Operating system: ", system);
```

Trimming during execution and trimming when retrieving the output provide equivalent output:

```shl
first := exec(proc("printf", "hello\n"), true);
second := exec(proc("printf", "hello\n"));

assert(exec::stdout(first) == exec::stdout_trim(second));
```

**Error behaviour**

An invalid execution result results in a runtime error.

This function does not modify the operating system error.

## exec::exit_code

**Signature**

```text
exec::exit_code(result: exec_result) -> int
```

Returns the exit code of an execution result.

For a pipeline, this is the exit code of the final process.

When a process terminates normally, its exit code is returned. When it terminates due to a signal, the returned value is `128 + signal number`.

An exit code of zero conventionally indicates success. The meaning of other exit codes depends on the executable.

**Example**

```shl
result := exec(proc("false"));

assert(error_code() == 0);
assert(!exec::success(result));

println("Exit code: ", exec::exit_code(result));
```

**Error behaviour**

An invalid execution result results in a runtime error.

This function does not modify the operating system error.

## Handling execution failures

It is important to distinguish between failure to execute a command and a command that executes successfully but returns a non-zero exit code.

| Condition | Operating system error | Execution result |
|---|---|---|
| Process exits with code zero | No | Valid |
| Process exits with a non-zero code | No | Valid |
| Process terminates due to a signal | No | Valid |
| Process cannot be started | Yes | Invalid |
| Input/output operation fails | Yes | Invalid |
| Waiting for a process fails | Yes | Invalid |

A typical execution pattern is:

```shl
result := exec(proc("uname", "-s"));

if (error_code() != 0) {
    println("Execution error: ", error_message());
    exit(1);
}

if (!exec::success(result)) {
    println("Command failed: ", exec::exit_code(result));
    exit(1);
}

println(exec::stdout_trim(result));
```

Always check for operating system errors before inspecting an execution result when execution failure is possible.

## Output trimming

Trailing whitespace is preserved by default.

Use the optional `trim` argument when the original trailing whitespace is not required:

```shl
result := exec(proc("whoami"), true);
username := exec::stdout(result);
```

Alternatively, use `exec::stdout_trim()` to retrieve trimmed output without modifying the execution result:

```shl
result := exec(proc("whoami"));
username := exec::stdout_trim(result);
```

Preserving whitespace is useful when passing captured output to another process or writing it to a file.

## Reusing pipelines

A pipeline can be constructed once and executed with different inputs:

```shl
pipeline := proc("sort") | proc("uniq");

first := exec("banana\napple\nbanana\n", pipeline);
second := exec("orange\npear\norange\n", pipeline);

print(exec::stdout(first));
print(exec::stdout(second));
```

Constructing the pipeline does not start any processes. Each call to `exec()` performs a separate execution.

## Current limitations

- Standard error cannot be captured separately.
- Standard output is collected in memory.
- Execution timeouts are not supported.
- Pipeline success is determined by the final process, not every process in the pipeline.
- SIGPIPE handling is not yet complete. A process that closes its standard input early may cause the interpreter to terminate when writing to the closed pipe.
- Some failures during POSIX process setup are not yet handled explicitly.
