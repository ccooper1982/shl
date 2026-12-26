# Standard Library

The shl standard library provides a collection of native functions designed to support shell scripting and system automation.

These functions provide common operations for working with strings, arrays, files, directories and external programs without requiring additional libraries or external dependencies.

The standard library is available to every script. No explicit imports are required.

## Organisation

Native functions are grouped according to their purpose.

General-purpose functions, such as `println()`, `assert()` and `to_int()`, are available without a qualified name.

Other functions use qualified names to identify the group to which they belong.

```shl
println("Hello, World!");

length := str::size("Hello");
numbers := [1, 2, 3];
count := array::size(numbers);
```

The `::` separator distinguishes the function group from the function name.

For example, `str::size()` operates on a string, whereas `array::size()` operates on an array.

## Function groups

| Group | Description |
| --- | --- |
| [Core Functions](core.md) | General-purpose operations, console input and output, type conversions, formatting, assertions and error reporting. |
| [Strings](strings.md) | String manipulation, searching, comparison, splitting and joining. |
| [Arrays](arrays.md) | Array manipulation, searching, sorting and collection operations. |
| [Paths](paths.md) | Filesystem paths, directory listings and filesystem queries. |
| [Files](files.md) | File creation, modification and other file operations. |
| [Processes](processes.md) | Process construction and executable availability. |
| [Execution](exec.md) | Process and pipeline execution, captured output and exit status. |

## Calling native functions

Native functions are called using the same syntax as user-defined functions.

```shl
message := "Hello, World!";

assert(str::size(message) == 13);

println(message);
```

The number and types of arguments supplied to a native function are checked during semantic analysis.

Some native functions accept a variable number of arguments.

```shl
println("The answer is ", 42);

numbers := [1, 2, 3];

array::append(ref numbers, 4, 5, 6);
```

Others accept optional arguments that modify their behaviour.

```shl
numbers := [3, 1, 2];

array::sort(ref numbers);
assert(numbers == [1, 2, 3]);

array::sort(ref numbers, false);
assert(numbers == [3, 2, 1]);
```

The supported arguments and their types are described in the documentation for each function.

## Functions that modify values

Some native functions modify an existing variable rather than returning a modified copy.

These functions require the variable to be passed by reference using the `ref` keyword.

```shl
names := ["Charlie", "Alice", "Bob"];

array::sort(ref names);

assert(names == ["Alice", "Bob", "Charlie"]);
```

The explicit use of `ref` makes it clear at the call site that the supplied variable may be modified.

See [Reference Parameters](../language/references.md) for further information.

## Error handling

Native functions may encounter errors during execution.

Some errors, such as invalid array accesses, result in a runtime error and terminate the script.

Other failures, particularly those involving the filesystem or operating system, can be handled by the script.

```shl
if (!file::write("example.txt", "Hello, World!\n")) {
    println("Failed to write file: ", error_message());
}
```

The `error_code()` and `error_message()` functions provide additional information about reported errors.

!!! important "Check errors immediately"
    Subsequent standard library operations may clear or replace the current error information. Check the result of an operation and any associated error information before performing another operation that may affect it.

The error behaviour of individual native functions is described in their respective documentation.

See [Error Handling](../language/errors.md) for further information.

## Combining native functions

Native functions are designed to be combined with one another and with the language's built-in features.

The following example obtains a list of C++ source files in the current directory, sorts them and formats the result as a string.

```shl
files := path::list_ext(".", ".cpp");

assert(error_code() == 0, error_message());

array::sort(ref files);

println("Found ", array::size(files), " C++ source files.");

if (!array::is_empty(files)) {
    println(str::join(files, "\n"));
}
```

Native functions can also be combined with external programs through processes and pipelines.

```shl
names := ["Charlie", "Alice", "Bob", "Alice"];

input := str::join(names, "\n") + "\n";

pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);

assert(error_code() == 0, error_message());
assert(exec::success(result));

println(exec::stdout(result));
```

This combination of native functions and external programs allows scripts to perform system automation tasks using a consistent, statically typed language.

## Function signatures

The standard library reference uses function signatures to describe the arguments accepted by native functions and their return types.

The following notation is used throughout the reference:

| Notation | Description |
| --- | --- |
| `name: type` | A required argument of the specified type. |
| `name: ref type` | An argument passed by reference. |
| `name: any` | An argument of any supported type. |
| `name: type...` | A variable number of arguments of the specified type. |
| `name: type = value` | An optional argument with a default value. |
| `A \| B` | An argument that accepts either type. |
| `T` | A type determined by another argument. |
| `-> type` | The return type of the function. |
| `-> void` | The function does not return a value. |

For example:

```text
fmt(format: str, values: any...) -> str
```

This function accepts a required string argument followed by zero or more additional arguments, and returns a string.

Variadic functions may impose restrictions on the number and types of arguments supplied. These restrictions are described in the documentation for each function.

!!! note "Documentation notation"
    Function signatures describe the interfaces of native functions. Notation such as `any`, `T`, `...`, alternative types and default parameter values does not represent syntax available when defining user-defined functions in shl.
    
## Further reading

- [Language Guide](../language/types_variables.md)
- [Core Functions](core.md)
- [Processes and Pipelines](../language/pipelines.md)
- [Practical Scripts](../examples/scripts.md)
