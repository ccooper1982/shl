# Functions

Functions allow a sequence of statements to be grouped into a reusable unit. They can accept parameters, perform operations and optionally return a value to the caller.

## Defining a function

Functions are defined using the `fn` keyword, followed by the function name, a parameter list and a function body.

```shl
fn greet() {
    println("Hello, World!");
}
```

The function can then be called by specifying its name followed by parentheses:

```shl
greet();
```

A function definition does not execute its body. The body is executed when the function is called.

!!! important "Mandatory braces"
    Opening and closing braces (`{` and `}`) are required around the function body, even when it contains only a single statement.

## Parameters

Functions can accept parameters, allowing values to be supplied by the caller.

Each parameter must have an explicitly specified type.

```shl
fn greet(name: str) {
    println("Hello, ", name, "!");
}

greet("Alice");
greet("Bob");
```

Multiple parameters are separated by commas.

```shl
fn describe(name: str, age: int) {
    println(name, " is ", age, " years old.");
}

describe("Alice", 30);
```

Arguments are supplied in the same order as the corresponding parameters.

The number and types of arguments must match the function's parameter list. Incorrect function calls are detected during semantic analysis.

```shl
describe("Alice");       # Error: missing argument.
describe(30, "Alice");   # Error: incompatible argument types.
describe("Alice", 30, true); # Error: too many arguments.
```

## Return types

A function that returns a value must specify its return type using `->`, followed by the type.

```shl
fn add(a: int, b: int) -> int {
    return a + b;
}
```

The general syntax for a function definition is:

```text
fn name(parameters) -> return_type {
    statements
}
```

The value returned by the function can be assigned to a variable or used directly within an expression.

```shl
result := add(10, 20);

assert(result == 30);
assert(add(5, 5) * 2 == 20);

println(add(1, 2));
```

The returned value must be compatible with the function's specified return type.

```shl
fn invalid() -> int {
    return "Hello"; # Error: incompatible return type.
}
```

## Functions without a return value

Functions that do not return a value omit the return type.

```shl
fn print_separator() {
    println("--------------------");
}

print_separator();
```

Such functions can perform operations but cannot be used where a value is required.

```shl
result := print_separator(); # Error: function does not return a value.
```

A function without a return value can use an empty `return` statement to terminate execution early.

```shl
fn greet(name: str) {
    if (name == "") {
        return;
    }

    println("Hello, ", name, "!");
}
```

## Passing arguments by value

By default, arguments are passed by value. Modifying a parameter within a function does not modify the corresponding variable in the caller.

```shl
fn increment(value: int) -> int {
    value += 1;
    return value;
}

number := 10;
result := increment(number);

assert(number == 10);
assert(result == 11);
```

This also applies to arrays.

```shl
fn append_number(numbers: int[]) -> int[] {
    array::append(ref numbers, 4);
    return numbers;
}

original := [1, 2, 3];
modified := append_number(original);

assert(original == [1, 2, 3]);
assert(modified == [1, 2, 3, 4]);
```

## Reference parameters

A parameter can be defined using the `ref` keyword to allow a function to modify a variable belonging to the caller.

```shl
fn increment(value: ref int) {
    value += 1;
}

number := 10;

increment(ref number);

assert(number == 11);
```

The `ref` keyword is required both in the parameter definition and at the call site.

This makes it explicit that a function may modify the supplied variable.

See [Reference Parameters](references.md) for further information.

## Returning arrays

Functions can accept and return arrays in the same way as other types.

The element type is specified by appending `[]` to the type.

```shl
fn even_numbers(numbers: int[]) -> int[] {
    result: int[];

    for (number in numbers) {
        if (number % 2 == 0) {
            array::append(ref result, number);
        }
    }

    return result;
}

numbers := even_numbers([1, 2, 3, 4, 5, 6]);

assert(numbers == [2, 4, 6]);
```

See [Arrays](arrays.md) for further information.

## Conditional returns

A return statement can include a condition, allowing a function to return early without requiring a separate `if` block.

```shl
fn status_message(code: int) -> str {
    return "OK" if (code == 200);
    return "Bad Request" if (code == 400);
    return "Not Found" if (code == 404);

    return "Unknown";
}

assert(status_message(200) == "OK");
assert(status_message(404) == "Not Found");
assert(status_message(500) == "Unknown");
```

The return expression is only evaluated when the condition evaluates to `true`.

Conditional returns are particularly useful for guard clauses.

```shl
fn first_or_default(numbers: int[], fallback: int) -> int {
    return fallback if (array::is_empty(numbers));

    return numbers[0];
}
```

See [Control Flow](control_flow.md) for further information.

## Calling other functions

A function can call other functions, allowing more complex operations to be composed from smaller, reusable functions.

```shl
fn square(value: int) -> int {
    return value * value;
}

fn sum_of_squares(a: int, b: int) -> int {
    return square(a) + square(b);
}

assert(sum_of_squares(3, 4) == 25);
```

## Recursion

A function can call itself. This is known as recursion.

A recursive function should have a terminating condition to prevent unbounded recursion.

```shl
fn factorial(n: int) -> int {
    assert(n >= 0);

    return 1 if (n <= 1);

    return n * factorial(n - 1);
}

assert(factorial(0) == 1);
assert(factorial(1) == 1);
assert(factorial(5) == 120);
```

Each recursive call has its own parameters and local variables.

!!! warning
    Recursive functions should have a reachable terminating condition. Excessive recursion may exhaust the available stack space.

## Native functions

In addition to user-defined functions, shl provides a collection of built-in functions, referred to as native functions.

Native functions are called using the same syntax as user-defined functions.

```shl
println("Hello, World!");

length := str::size("Hello");
assert(length == 5);
```

Many native functions are grouped by purpose using qualified names, such as `str::`, `array::` and `path::`.

See the [Standard Library](../stdlib/index.md) for a complete reference of the available native functions.
