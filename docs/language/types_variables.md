# Types and Variables

shl is a statically typed language. The type of a variable is determined when it is declared and cannot change during its lifetime.

Types can be specified explicitly or inferred from an initial value.

## Built-in types

shl provides the following fundamental types:

| Type | Description | Example |
| --- | --- | --- |
| `int` | 64-bit signed integer | `42` |
| `dec` | 64-bit floating-point number | `3.14` |
| `bool` | Boolean value | `true` |
| `str` | String | `"Hello"` |

Additional types are provided for representing external processes, pipelines and execution results. These are described in [Processes and Pipelines](pipelines.md).

## Variable declarations

A variable can be declared by explicitly specifying its type:

```shl
count: int = 10;
price: dec = 9.99;
enabled: bool = true;
name: str = "Alice";
```

The general syntax is:

```text
name: type = expression;
```

A variable may also be declared without an explicit initial value:

```shl
count: int;
name: str;
```

## Type inference

The `:=` operator declares a variable and infers its type from the supplied expression.

```shl
count := 10;
price := 9.99;
enabled := true;
name := "Alice";
```

These declarations are equivalent to the explicitly typed declarations shown earlier.

Type inference is not restricted to literal values. The type can also be inferred from an expression or a function's return type.

```shl
total := 10 + 20;
length := str::size("Hello");
```

Type inference does not make a variable dynamically typed. Its type remains fixed after declaration.

## Assignment

The `=` operator assigns a new value to an existing variable.

```shl
count := 10;
count = 20;

println(count);
```

The assigned value must be compatible with the variable's type.

```shl
count := 10;
count = "Hello"; # Error: incompatible types.
```

The distinction between `:=` and `=` is important:

- `:=` declares a new variable with an inferred type
- `=` assigns a value to an existing variable

## Compound assignment

shl supports compound assignment using the `+=` and `-=` operators.

```shl
count := 10;

count += 5;
count -= 2;

assert(count == 13);
```

The `+=` operator can also be used to append to a string:

```shl
message := "Hello";
message += ", World!";

println(message);
```

The availability of a compound assignment operator depends on the operand types.

## Type conversions

Explicit type conversions can be performed using the following built-in functions:

| Function | Return type |
| --- | --- |
| `to_int()` | `int` |
| `to_dec()` | `dec` |
| `to_bool()` | `bool` |
| `to_str()` | `str` |

For example:

```shl
number := to_int("42");
message := "The answer is " + to_str(number);

println(message);
```

See [Core Functions](../stdlib/core.md) for supported conversions and their behaviour.

## Arrays

An array contains elements of a single type.

Array types are specified by appending `[]` to the element type.

```shl
numbers: int[] = [1, 2, 3];
names: str[] = ["Alice", "Bob"];
```

Array types can also be inferred:

```shl
numbers := [1, 2, 3];
```

An empty array requires type information, as its element type cannot be inferred from its contents.

```shl
numbers: int[];

numbers = [];
```

The following declaration is invalid:

```shl
numbers := []; # Error: cannot infer the element type.
```

See [Arrays](arrays.md) for more information on creating, accessing and manipulating arrays.
