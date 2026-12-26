# Your first script

This guide introduces the basics of writing and executing a shl script.

## Hello, World!

Create a file named `hello.shl` with the following contents:

```shl
println("Hello, World!");
```

Run the script:

```bash
shl hello.shl
```

Output:

```text
Hello, World!
```

## Executable scripts

Like traditional shell scripts, shl scripts can be executed directly by including a shebang at the beginning of the file:

```shl
#!/usr/bin/env shl

println("Hello, World!");
```

Make the script executable:

```bash
chmod +x hello.shl
```

You can now run it directly:

```bash
./hello.shl
```

## Variables

Variables can be declared with an explicit type or have their type inferred from their initial value.

```shl
name: str = "Alice";
age := 30;

println(name, " is ", age, " years old.");
```

- The `:=` operator declares a variable and infers its type.
- In this example, `age` is inferred as an `int` and `name` is a `str`
- Once declared, a variable's type cannot change.

## Functions

Functions are defined using the `fn` keyword.

```shl
fn greet(name: str) {
    println("Hello, ", name, "!");
}

greet("Alice");
greet("Bob");
```

Functions that return a value specify their return type using `->`:

```shl
fn add(a: int, b: int) -> int {
    return a + b;
}

println(add(10, 20));
```

- Unless `void`, you must always define the return type
- Function overloading is not supported

## Arrays and iteration

Arrays contain elements of the same type and can be iterated over using a `for` loop.

```shl
names := ["Alice", "Bob", "Charlie"];

for (name in names) {
    println("Hello, ", name, "!");
}
```

## Executing external processes

External processes are constructed using `proc()` and executed using `exec()`.

```shl
result := exec(proc("uname", "-s"), true);

assert(exec::success(result));

println("Operating system: ", exec::stdout(result));
```

The `true` argument instructs `exec()` to trim trailing whitespace from the captured output.

Multiple processes can be connected using the pipeline operator (`|`):

```shl
pipeline := proc("seq", 1, 10) | proc("wc", "-l");

result := exec(pipeline, true);
assert(exec::success(result));

println("Line count: ", exec::stdout(result));
```

## Comments

Single line comments begin with `#` and continue to the end of the line.

```shl
# This is a comment.
name := "Alice";

println(name); # Print the name.
```

Multiple line comments begin with `/#` and end with `#/`.

```shl
/# This is a comment
over multiple lines.
The starting '#' on each line is optional.
#/
```

## What's next?

You've now seen some of the fundamental features of shl.

Continue with the [Language Guide](../language/types_variables.md) to learn more about the language's syntax and semantics, or explore the [Standard Library](../stdlib/index.md) to discover its built-in functionality.
