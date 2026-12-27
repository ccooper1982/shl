# Core Functions

Core functions provide general-purpose operations for console input and output, script control, error reporting, environment variables, type conversions and command-line arguments.

## Console output

### print()

```text
print(values: any...) -> void
```

Writes one or more values to standard output without appending a newline.

**Parameters**

| Parameter | Description |
| --- | --- |
| `values` | One or more values to display. |

Values are written consecutively without automatically inserting spaces or other separators.

Arrays are displayed within square brackets, with elements separated by commas. String elements within arrays are enclosed in double quotes.

**Example**

```shl
print("Hello");
print(", World!");
println();
```

Output:

```text
Hello, World!
```

Multiple values can be supplied in a single call.

```shl
name := "Alice";
age := 30;

print(name, " is ", age, " years old.\n");
```

Arrays can also be displayed directly.

```shl
print([1, 2, 3], "\n");
print(["Alice", "Bob"], "\n");
```

Output:

```text
[1, 2, 3]
["Alice", "Bob"]
```

### println()

```text
println(values: any...) -> void
```

Writes values to standard output followed by a newline.

**Parameters**

| Parameter | Description |
| --- | --- |
| `values` | Zero or more values to display. |

Like `print()`, values are written consecutively without automatically inserting separators.

Calling `println()` without arguments writes a single newline.

**Example**

```shl
println("Hello, World!");
println();
println("The answer is ", 42);
```

Output:

```text
Hello, World!

The answer is 42
```

### fmt()

```text
fmt(format: str, values: any...) -> str
```

Constructs a formatted string by substituting values into a format string.

Unlike `print()` and `println()`, this function returns a string rather than writing to standard output.

**Parameters**

| Parameter | Description |
| --- | --- |
| `format` | A format string containing optional replacement fields. |
| `values` | Zero or more values to format. |

Supported value types include `int`, `dec`, `bool`, `str` and arrays.

Arrays are converted to their string representation before formatting.

**Return value**

The formatted string.

**Error behaviour**

A runtime error occurs if the format string is invalid, a replacement field cannot be satisfied, or an unsupported value type is supplied.

**Examples**

Basic formatting:

```shl
message := fmt("Hello, {}!", "Alice");

assert(message == "Hello, Alice!");
```

Multiple values:

```shl
message := fmt("{} is {} years old.", "Alice", 30);

println(message);
```

Positional arguments:

```shl
assert(fmt("{1}, {0}", "Alice", "Bob") == "Bob, Alice");
```

Decimal precision:

```shl
assert(fmt("{:.2f}", 3.14159) == "3.14");
```

Padding:

```shl
assert(fmt("{:04d}", 42) == "0042");
```

Hexadecimal and binary formatting:

```shl
assert(fmt("{:x}", 255) == "ff");
assert(fmt("{:b}", 10) == "1010");
```

Literal braces can be produced by doubling them.

```shl
assert(fmt("{{{}}}", 42) == "{42}");
```

Formatting uses the syntax provided by the [{fmt} library](https://fmt.dev/latest/syntax/).

!!! tip
    Use `println()` directly when simply displaying multiple values. Use `fmt()` when constructing a string or when specific formatting is required.

## Script control

### exit()

```text
exit(status: int) -> void
```

Immediately terminates script execution with the specified exit status.

The script can be terminated from any point during execution, including from within a function or loop.

**Parameters**

| Parameter | Description |
| --- | --- |
| `status` | An exit status between `0` and `255`, inclusive. |

By convention, an exit status of zero indicates success, while a non-zero status indicates an unsuccessful outcome.

**Error behaviour**

A runtime error occurs if the supplied exit status is outside the permitted range.

**Example**

```shl
if (!proc::exists("git")) {
    println("Git is required to run this script.");
    exit(1);
}

println("Git is available.");
exit(0);
```

Statements following an executed `exit()` call are not executed.

### assert()

```text
assert(condition: bool) -> void
assert(condition: bool, message: str) -> void
```

Verifies that a condition evaluates to `true`.

**Parameters**

| Parameter | Description |
| --- | --- |
| `condition` | The condition to verify. |
| `message` | An optional message describing the assertion. |

**Error behaviour**

If the condition evaluates to `false`, an assertion failure occurs and script execution terminates.

Assertions remain active during normal script execution.

**Examples**

```shl
number := 10;

assert(number > 0);
assert(number < 100, "Number must be less than 100.");
```

Assertions are useful for testing functions.

```shl
fn square(number: int) -> int {
    return number * number;
}

assert(square(5) == 25);
assert(square(-5) == 25);
assert(square(0) == 0);
```

See [Error Handling](../language/errors.md) for further information.

## Console input

### prompt()

```text
prompt(msg: str) -> str
```

Displays a message and reads a line from standard input.

The message is written without appending a newline, and standard output is flushed before input is read.

**Parameters**

| Parameter | Description |
| --- | --- |
| `msg` | The message to display before reading input. |

**Return value**

The line read from standard input, excluding its terminating newline.

An empty line is returned as an empty string.

**Error behaviour**

A runtime error occurs if input cannot be read, including when the end of the input stream is reached before a line can be obtained.

**Example**

```shl
name := prompt("Enter your name: ");

if (name == "") {
    println("No name supplied.");
} else {
    println("Hello, ", name, "!");
}
```

## Error reporting

### error_code()

```text
error_code() -> int
```

Returns the currently recorded error code.

**Return value**

An integer representing the current error code. Zero indicates that no error is recorded.

Calling this function does not clear or modify the recorded error.

**Example**

```shl
files := path::list(".");

if (error_code() != 0) {
    println("Failed to list directory: ", error_message());
}
```

### error_message()

```text
error_message() -> str
```

Returns a human-readable description of the currently recorded error.

**Return value**

A string describing the current error code.

The returned message depends on the underlying error and operating system.

Calling this function does not clear or modify the recorded error.

**Example**

```shl
if (!file::write("example.txt", "Hello\n")) {
    println("Error code: ", error_code());
    println("Error message: ", error_message());
}
```

!!! important
    Check error information immediately after an operation that may fail. Subsequent standard library operations may clear or replace the recorded error.

See [Error Handling](../language/errors.md) for further information.

## Environment

### home()

```text
home() -> str
```

Obtains the current user's home directory.

The home directory is obtained from the `HOME` environment variable. If `HOME` is unset or empty, the user's home directory is obtained from the system account database.

If the home directory cannot be determined, a runtime error occurs.

**Return value**

A string containing the home directory path.

**Error behaviour**

A runtime error occurs if the operating system reports an error while retrieving the user account information.

**Example**

```shl
println("Home directory: ", home());

config_directory := home() + "/.config";

println("Configuration directory: ", config_directory);
```

### env::get()

```text
env::get(name: str) -> str
```

Obtains the value of an environment variable.

**Parameters**

| Parameter | Description |
| --- | --- |
| `name` | The name of the environment variable. |

**Return value**

The value of the environment variable, or an empty string if the variable does not exist.

An existing environment variable containing an empty value also produces an empty string.

Use `env::exists()` to distinguish between an empty variable and a variable that does not exist.

**Example**

```shl
editor := env::get("EDITOR");

if (editor == "") {
    editor = "vi";
}

println("Editor: ", editor);
```

### env::set()

```text
env::set(name: str, value: str) -> bool
```

Creates or updates an environment variable in the current process.

If the variable already exists, its value is replaced.

**Parameters**

| Parameter | Description |
| --- | --- |
| `name` | The name of the environment variable. Must not be empty or contain an `=` character. |
| `value` | The value to assign. |

Changes affect the current shl process and are inherited by external programs subsequently executed by the script.

Changes do not modify the environment of the parent process.

**Return value**

Returns `true` if the environment variable was successfully created or updated. Otherwise, returns `false`.

**Error behaviour**

The current error state is cleared before attempting to set the environment variable.

If the operation fails, `error_code()` and `error_message()` provide information about the failure.

Possible causes of failure include:

- An empty variable name.
- A variable name containing an `=` character.
- Insufficient memory.

**Examples**

Creating an environment variable:

```shl
assert(env::set("SHL_EXAMPLE", "Hello"));

assert(env::exists("SHL_EXAMPLE"));
assert(env::get("SHL_EXAMPLE") == "Hello");
```

Updating an existing environment variable:

```shl
assert(env::set("SHL_EXAMPLE", "World"));
assert(env::get("SHL_EXAMPLE") == "World");
```

An environment variable can also be assigned an empty value.

```shl
assert(env::set("SHL_EXAMPLE", ""));

assert(env::exists("SHL_EXAMPLE"));
assert(env::get("SHL_EXAMPLE") == "");
```

Assigning an empty value does not remove the environment variable.

Handling a failed operation:

```shl
if (!env::set("INVALID=NAME", "Hello")) {
    println("Failed to set environment variable: ", error_message());
}
```

See [Error Handling](../language/errors.md) for further information.

### env::exists()

```text
env::exists(name: str) -> bool
```

Determines whether an environment variable exists.

**Parameters**

| Parameter | Description |
| --- | --- |
| `name` | The name of the environment variable. |

**Return value**

Returns `true` if the variable exists, including when its value is empty. Otherwise, returns `false`.

**Example**

```shl
if (env::exists("EDITOR")) {
    println("EDITOR is set to ", env::get("EDITOR"));
} else {
    println("EDITOR is not set.");
}
```

## Type conversions

shl provides explicit conversion functions for its primitive types.

Not every conversion between primitive types is supported.

| Source type | `to_int()` | `to_dec()` | `to_bool()` | `to_str()` |
| --- | --- | --- | --- | --- |
| `int` | Yes | Yes | Yes | Yes |
| `dec` | Yes | Yes | No | Yes |
| `bool` | No | No | Yes | Yes |
| `str` | Yes | Yes | Yes | Yes |

Unsupported conversions are rejected during semantic analysis. Invalid values supplied to otherwise supported conversions result in a runtime error.

Arrays, processes, pipelines and execution results are not supported by these conversion functions.

### to_int()

```text
to_int(value: int | dec | str) -> int
```

Converts a supported value to an integer.

**Parameters**

| Parameter | Description |
| --- | --- |
| `value` | An integer, decimal or string value. |

**Return value**

- An integer is returned unchanged.
- A decimal is converted to an integer by truncating its fractional part towards zero.
- A string is parsed as a base-10 integer.

When converting a string, the entire string must contain a valid integer representation. Leading and trailing whitespace are not accepted.

**Error behaviour**

Unsupported source types are rejected during semantic analysis.

A runtime error occurs if:

- A string does not contain a valid integer representation.
- A string contains additional characters that are not part of the integer.
- The converted value is outside the representable integer range.
- A decimal value is NaN or infinity.

**Examples**

Converting integers and decimals:

```shl
assert(to_int(42) == 42);
assert(to_int(3.9) == 3);
assert(to_int(-3.9) == -3);
assert(to_int(0.9) == 0);
assert(to_int(-0.9) == 0);
```

Converting strings:

```shl
assert(to_int("123") == 123);
assert(to_int("-42") == -42);
assert(to_int("0") == 0);
```

The following conversions produce runtime errors:

```shl
to_int("123abc");
to_int("3.5");
to_int("");
to_int("9223372036854775808");
```

### to_dec()

```text
to_dec(value: int | dec | str) -> dec
```

Converts a supported value to a decimal.

**Parameters**

| Parameter | Description |
| --- | --- |
| `value` | An integer, decimal or string value. |

**Return value**

- A decimal is returned unchanged.
- An integer is converted to a decimal.
- A string is parsed as a floating-point number.

Large integers may lose precision when converted to a decimal.

When converting a string, the entire string must contain a valid floating-point representation. Leading and trailing whitespace are not accepted.

Scientific notation is supported when converting strings.

**Error behaviour**

Unsupported source types are rejected during semantic analysis.

A runtime error occurs if:

- A string cannot be parsed as a floating-point number.
- A string contains additional characters that are not part of the number.
- String conversion reports a numeric range error, including NaN, positive infinity or negative infinity

**Examples**

Converting numeric values:

```shl
assert(to_dec(42) == 42.0);
assert(to_dec(3.5) == 3.5);
```

Converting strings:

```shl
assert(to_dec("3.5") == 3.5);
assert(to_dec("-2.5") == -2.5);
assert(to_dec("42") == 42.0);
assert(to_dec("1e3") == 1000.0);
```

The following conversions produce runtime errors:

```shl
to_dec("3.5abc");
to_dec("hello");
to_dec("");
to_dec("1e999");
```

### to_bool()

```text
to_bool(value: int | bool | str) -> bool
```

Converts a supported value to a Boolean.

**Parameters**

| Parameter | Description |
| --- | --- |
| `value` | An integer, Boolean or string value. |

**Return value**

A Boolean determined according to the following rules:

| Input | Result |
| --- | --- |
| Boolean | The original value. |
| Integer equal to zero | `false` |
| Any non-zero integer | `true` |
| String `"true"` | `true` |
| String `"1"` | `true` |
| String `"false"` | `false` |
| String `"0"` | `false` |

Only the four specified string representations are accepted. String comparisons are case-sensitive.

**Error behaviour**

Unsupported source types are rejected during semantic analysis.

A runtime error occurs if a string does not contain one of the supported Boolean representations.

**Examples**

Converting Boolean values:

```shl
assert(to_bool(true));
assert(!to_bool(false));
```

Converting integers:

```shl
assert(to_bool(1));
assert(to_bool(42));
assert(to_bool(-10));
assert(!to_bool(0));
```

Converting strings:

```shl
assert(to_bool("true"));
assert(to_bool("1"));
assert(!to_bool("false"));
assert(!to_bool("0"));
```

The following conversions produce runtime errors:

```shl
to_bool("TRUE");
to_bool("flase");
to_bool("2");
to_bool("");
```

!!! note
    String conversion is intentionally strict. Unrecognised values, including misspellings, are rejected rather than silently converted.

### to_str()

```text
to_str(value: int | dec | bool | str) -> str
```

Converts a primitive value to a string.

**Parameters**

| Parameter | Description |
| --- | --- |
| `value` | An integer, decimal, Boolean or string value. |

**Return value**

The string representation of the supplied value.

Strings are returned unchanged. Boolean values are represented as `"true"` or `"false"`.

**Error behaviour**

Unsupported source types result in a runtime error.

**Examples**

```shl
assert(to_str(42) == "42");
assert(to_str(-10) == "-10");
assert(to_str(true) == "true");
assert(to_str(false) == "false");
assert(to_str("Hello") == "Hello");
```

For control over numeric formatting, including decimal precision, use `fmt()`.

```shl
assert(fmt("{:.2f}", 3.14159) == "3.14");
```

## Script arguments

Script arguments allow values to be supplied when invoking a shl script.

For example:

```bash
shl example.shl Alice 42 3.5 true
```

Arguments are accessed using zero-based indices.

Typed argument functions perform conversions when retrieving an argument. Like the general-purpose conversion functions, they perform strict string parsing and reject invalid representations rather than silently converting them.

### arg_count()

```text
arg_count() -> int
```

Obtains the number of arguments available to the script.

**Return value**

The number of script arguments.

**Example**

```shl
println("Number of arguments: ", arg_count());
```

The argument count can be checked before accessing individual arguments.

```shl
if (arg_count() < 1) {
    println("Usage: example.shl <name>");
    exit(1);
}
```

### arg_str()

```text
arg_str(index: int) -> str
```

Obtains a script argument as a string.

**Parameters**

| Parameter | Description |
| --- | --- |
| `index` | The zero-based index of the argument. |

**Return value**

The argument at the specified index.

**Error behaviour**

A runtime error occurs if the index is negative or outside the available argument range.

**Example**

Given the following invocation:

```bash
shl example.shl Alice
```

The argument can be retrieved as follows:

```shl
assert(arg_count() == 1);
assert(arg_str(0) == "Alice");
```

### arg_int()

```text
arg_int(index: int) -> int
```

Obtains a script argument and parses it as a base-10 integer.

**Parameters**

| Parameter | Description |
| --- | --- |
| `index` | The zero-based index of the argument. |

**Return value**

The integer represented by the argument.

**Error behaviour**

A runtime error occurs if:

- The index is outside the available argument range.
- The argument is not a valid integer.
- The value is outside the representable integer range.
- The argument contains additional characters that are not part of the integer.

**Example**

Given the following invocation:

```bash
shl example.shl 42
```

```shl
assert(arg_int(0) == 42);
```

An argument such as `"42abc"` is rejected rather than partially converted.

Leading and trailing whitespace are not accepted.

### arg_dec()

```text
arg_dec(index: int) -> dec
```

Obtains a script argument and parses it as a floating-point number.

**Parameters**

| Parameter | Description |
| --- | --- |
| `index` | The zero-based index of the argument. |

**Return value**

The decimal represented by the argument.

**Error behaviour**

A runtime error occurs if:

- The index is outside the available argument range.
- The argument cannot be parsed as a floating-point number.
- The conversion reports a numeric range error, including NaN, positive infinity or negative infinity.
- The argument contains additional characters that are not part of the number.

Leading and trailing whitespace are not accepted.

**Example**

Given the following invocation:

```bash
shl example.shl 3.5
```

```shl
assert(arg_dec(0) == 3.5);
```

### arg_bool()

```text
arg_bool(index: int) -> bool
```

Obtains a script argument and parses it as a Boolean.

**Parameters**

| Parameter | Description |
| --- | --- |
| `index` | The zero-based index of the argument. |

**Return value**

The Boolean represented by the argument.

Only the following string representations are accepted:

| Argument | Result |
| --- | --- |
| `"true"` | `true` |
| `"1"` | `true` |
| `"false"` | `false` |
| `"0"` | `false` |

Values are case-sensitive.

**Error behaviour**

A runtime error occurs if the index is outside the available argument range or the argument does not contain one of the supported Boolean representations.

!!! important
    Boolean argument parsing is intentionally strict. Unrecognised values, including misspellings, are rejected rather than silently converted.

**Example**

Given the following invocation:

```bash
shl example.shl true
```

```shl
assert(arg_bool(0));
```

## Practical example

The following script demonstrates argument validation, typed argument retrieval, environment variables, formatting and exit statuses.

```shl
#!/usr/bin/env shl

if (arg_count() != 2) {
    println("Usage: example.shl <name> <count>");
    exit(1);
}

name := arg_str(0);
count := arg_int(1);

if (count < 1) {
    println("Count must be greater than zero.");
    exit(1);
}

println("Home directory: ", home());

index := 0;

while (index < count) {
    println(fmt("{:03d}: Hello, {}!", index + 1, name));
    index += 1;
}
```

Invoking the script:

```bash
shl example.shl Alice 3
```

Example output:

```text
Home directory: /home/alice
001: Hello, Alice!
002: Hello, Alice!
003: Hello, Alice!
```

## Further reading

- [Types and Variables](../language/types_variables.md)
- [Functions](../language/functions.md)
- [Error Handling](../language/errors.md)
- [String Functions](strings.md)
