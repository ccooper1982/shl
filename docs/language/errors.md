# Error Handling

Errors can occur at different stages of a script's execution.

shl distinguishes between errors detected before execution, errors encountered during execution, and failures reported by standard library functions or external programs.

Understanding these distinctions allows scripts to detect failures and respond appropriately.

## Syntax errors

Syntax errors occur when a script does not conform to the grammar of the language.

For example, the following statement is missing a semicolon:

```shl
number := 10
```

Similarly, control flow blocks must be enclosed in braces.

```shl
if (true)
    println("Hello");
```

Syntax errors are detected before the script is executed. The script must be corrected before execution can proceed.

## Semantic errors

A script may be syntactically valid but contain operations that are not permitted by the language.

These errors are detected during semantic analysis.

Common examples include:

- Referencing an undefined variable.
- Calling an undefined function.
- Supplying incorrect argument types.
- Assigning a value of an incompatible type.
- Applying an operator to incompatible operands.
- Returning a value that does not match a function's return type.

For example:

```shl
number := 10;

number = "Hello"; # Semantic error.
```

Although the assignment is syntactically valid, a string cannot be assigned to a variable of type `int`.

Another example is calling a function with an incompatible argument:

```shl
fn square(number: int) -> int {
    return number * number;
}

square("Hello"); # Semantic error.
```

!!! note
    Semantic analysis takes place before execution. Errors can therefore be detected even within code that would not otherwise be executed.

## Runtime errors

Runtime errors occur when an operation cannot be completed during execution.

Unlike syntax and semantic errors, runtime errors may depend on values that are not known until the script is executed.

For example, accessing an array element outside its bounds results in a runtime error.

```shl
numbers := [10, 20, 30];

println(numbers[10]);
```

Other examples include integer division by zero and integer arithmetic overflow.

```shl
numerator := 10;
denominator := 0;

result := numerator / denominator;
```

A runtime error terminates the script.

shl does not provide a mechanism for catching runtime errors. Where possible, scripts should validate values before performing operations that may result in a runtime error.

```shl
fn divide_or_default(a: int, b: int, fallback: int) -> int {
    return fallback if (b == 0);

    return a / b;
}

assert(divide_or_default(10, 2, 0) == 5);
assert(divide_or_default(10, 0, 0) == 0);
```

## Preventing invalid operations

Conditional statements and conditional returns can be used to prevent invalid operations.

For example, an array should not be indexed without first ensuring that the requested element exists.

```shl
fn first_or_default(numbers: int[], fallback: int) -> int {
    return fallback if (array::is_empty(numbers));

    return numbers[0];
}
```

Logical operators also support short-circuit evaluation, allowing potentially invalid expressions to be guarded by another condition.

```shl
numbers: int[];

if (!array::is_empty(numbers) && numbers[0] == 10) {
    println("The first element is 10.");
}
```

The right-hand operand of `&&` is not evaluated when the left-hand operand evaluates to `false`.

Consequently, the array is not accessed when it is empty.

See [Operators](operators.md) for further information.

## Standard library errors

Some standard library functions perform operations that may fail for reasons outside the control of the script.

Examples include:

- Creating a file in a directory without sufficient permissions.
- Writing to a read-only filesystem.
- Listing the contents of an inaccessible directory.
- Removing a file that cannot be removed.
- Attempting to execute an unavailable program.

These failures do not necessarily terminate the script.

Functions may instead return a value indicating failure and provide additional error information through the standard library's error-reporting functions.

## Error codes and messages

The following functions provide information about reported errors:

| Function | Description |
| --- | --- |
| `error_code()` | Returns the current error code. |
| `error_message()` | Returns a human-readable description of the current error. |

An error code of zero indicates that no error is currently recorded.

For example, `file::write()` returns a Boolean indicating whether the file was successfully written.

```shl
if (!file::write("/nonexistent-directory/example.txt", "Hello\n")) {
    println("Failed to write file: ", error_message());
}
```

The script can respond to the failure rather than being terminated automatically.

!!! important "Check errors immediately"
    Error information should be inspected immediately after an operation that may fail. Subsequent standard library operations may clear or replace the recorded error.

## Distinguishing empty results from errors

Some functions return collections of values.

An empty collection does not necessarily indicate that an operation failed.

For example, `path::list_ext()` may return an empty array because no files with the specified extension were found.

```shl
files := path::list_ext(".", ".cpp");

if (error_code() != 0) {
    println("Failed to list files: ", error_message());
} else {
    println("Found ", array::size(files), " C++ source files.");
}
```

Checking the error code allows a valid empty result to be distinguished from a failed operation.

## External process failures

External programs report their execution status through an exit code.

By convention, an exit code of zero indicates success, while a non-zero exit code indicates an unsuccessful outcome.

```shl
result := exec(proc("false"));

assert(!exec::success(result));
assert(exec::exit_code(result) == 1);
```

A non-zero exit code does not automatically terminate the script.

The script can inspect the result and decide how to proceed.

```shl
result := exec(proc("git", "status"));

if (exec::success(result)) {
    println(exec::stdout(result));
} else {
    println("Git returned exit code ", exec::exit_code(result));
}
```

The meaning of a non-zero exit code depends on the external program. Some programs use non-zero exit codes to communicate expected outcomes rather than unexpected failures.

For example, `grep` returns an exit code of `1` when no matching lines are found.

## Execution errors versus exit codes

There is an important distinction between an external program returning a non-zero exit code and shl being unable to execute the program.

In the first case, the program was successfully launched and returned an exit status.

In the second case, an operating system error prevented execution from completing normally.

```shl
result := exec(proc("shl-nonexistent-executable"));

if (error_code() != 0) {
    println("Execution failed: ", error_message());
}
```

Error information should be checked before attempting to inspect the execution result when execution itself may have failed.

The following example demonstrates checking both kinds of failure:

```shl
fn run_git_status() {
    result := exec(proc("git", "status"));

    if (error_code() != 0) {
        println("Unable to execute Git: ", error_message());
        return;
    }

    if (!exec::success(result)) {
        println("Git returned exit code ", exec::exit_code(result));
        return;
    }

    println(exec::stdout(result));
}

run_git_status();
```

!!! important
    An operating system error code and an external program's exit code are different values and describe different kinds of failure.

See [Processes and Pipelines](pipelines.md) for further information.

## Assertions

The `assert()` function verifies that a condition evaluates to `true`.

```shl
number := 10;

assert(number > 0);
```

If the condition evaluates to `false`, an assertion failure occurs and the script terminates.

An optional message can provide additional information about the failure.

```shl
number := -10;

assert(number >= 0, "Number must not be negative.");
```

Assertions are particularly useful for:

- Testing functions.
- Verifying assumptions.
- Checking preconditions.
- Detecting unexpected program behaviour.

For example:

```shl
fn factorial(n: int) -> int {
    assert(n >= 0, "Factorial requires a non-negative integer.");

    return 1 if (n <= 1);

    return n * factorial(n - 1);
}

assert(factorial(0) == 1);
assert(factorial(5) == 120);
```

Assertions remain active during normal script execution.

!!! note
    Assertions are appropriate when a failed condition should terminate the script. Use ordinary conditional statements when a failure is expected and the script should be able to recover.

## Practical example

The following function reads the current Git branch using an external program and handles both execution errors and unsuccessful exit codes.

```shl
fn current_branch() -> str {
    result := exec(proc("git", "branch", "--show-current"), true);

    if (error_code() != 0) {
        println("Unable to execute Git: ", error_message());
        return "";
    }

    if (!exec::success(result)) {
        println("Git returned exit code ", exec::exit_code(result));
        return "";
    }

    return exec::stdout(result);
}

branch := current_branch();

if (branch != "") {
    println("Current branch: ", branch);
} else {
    println("No current branch available.");
}
```

This demonstrates how functions, conditional statements, execution results and error-reporting functions can be combined to handle failures explicitly.

## Summary

| Error category | Behaviour |
| --- | --- |
| Syntax error | Prevents script execution. |
| Semantic error | Prevents script execution. |
| Runtime error | Terminates script execution. |
| Assertion failure | Terminates script execution. |
| Recoverable standard library error | Allows the script to inspect the error and respond. |
| External process exit code | Allows the script to inspect the execution result and respond. |

Scripts should check the results of operations that may fail and handle those failures according to their intended behaviour.

## Further reading

- [Control Flow](control_flow.md)
- [Functions](functions.md)
- [Processes and Pipelines](pipelines.md)
- [Core Functions](../stdlib/core.md)
- [Execution Functions](../stdlib/exec.md)
