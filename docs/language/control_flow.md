# Control Flow

Control flow statements determine the order in which statements are executed.

shl provides conditional statements, loops, continue statements, break statements and return statements to control the execution of a script.

## Conditional statements

The `if` statement executes a block of statements when a condition evaluates to `true`.

!!! important "Mandatory braces"
    Unlike some programming languages, shl requires braces around
    all control flow blocks, even those containing a single statement.
    
```shl
temperature := 25;

if (temperature > 20) {
    println("It's warm outside.");
}
```

The condition must evaluate to a `bool`. Unlike some scripting languages, shl does not implicitly interpret integers, strings or arrays as Boolean values.

For example, the following is invalid:

```shl
count := 10;

if (count) {
    println("Count is non-zero.");
}
```

Instead, explicitly specify the condition:

```shl
if (count != 0) {
    println("Count is non-zero.");
}
```

### Else

An optional `else` block can be used to execute statements when the condition evaluates to `false`.

```shl
age := 25;

if (age >= 18) {
    println("Adult");
} else {
    println("Child");
}
```

Only one of the two blocks is executed.

### Else if

Multiple conditions can be evaluated using `else if`.

```shl
temperature := 15;

if (temperature >= 25) {
    println("Hot");
} else if (temperature >= 15) {
    println("Warm");
} else if (temperature >= 5) {
    println("Cool");
} else {
    println("Cold");
}
```

Conditions are evaluated in order. Once a condition evaluates to `true`, its corresponding block is executed and the remaining conditions are not evaluated.

### Combining conditions

Multiple conditions can be combined using the logical operators `&&`, `||` and `!`.

```shl
age := 25;
has_ticket := true;

if (age >= 18 && has_ticket) {
    println("Entry permitted.");
}
```

Logical operators use short-circuit evaluation, allowing subsequent conditions to safely depend on preceding conditions.

```shl
names: str[];

if (!array::is_empty(names) && names[0] == "Alice") {
    println("Alice is first.");
}
```

The indexing expression is not evaluated if the array is empty.

See [Operators](operators.md) for further information.

## While loops

A `while` loop repeatedly executes a block of statements while its condition evaluates to `true`.

```shl
count := 0;

while (count < 5) {
    println(count);
    count += 1;
}
```

Output:

```text
0
1
2
3
4
```

The condition is evaluated before each iteration. If the condition is initially `false`, the loop body is not executed.

As with conditional statements, the condition must evaluate to a `bool`.

### Infinite loops

A loop can be made unconditional by using `true` as its condition.

```shl
while (true) {
    println("Running...");
}
```

Unless execution is interrupted or otherwise terminated, the loop continues indefinitely. A `break` statement can be used to terminate the loop.

## For loops

A `for` loop iterates over the elements of an array.

```shl
names := ["Alice", "Bob", "Charlie"];

for (name in names) {
    println("Hello, ", name, "!");
}
```

Output:

```text
Hello, Alice!
Hello, Bob!
Hello, Charlie!
```

The general syntax is:

```text
for (variable in expression) {
    statements
}
```

The expression must evaluate to an array. The iteration variable's type is inferred from the array's element type.

Elements are visited in array order, and the loop body is executed once for each element.

If the array is empty, the loop body does not execute.

### Iterating over expressions

The array does not need to be stored in a variable. Any expression that evaluates to an array can be used.

```shl
for (number in [10, 20, 30]) {
    println(number);
}
```

This is particularly useful when working with functions that return arrays.

```shl
for (file in path::list_ext(".", ".cpp")) {
    println(file);
}
```

### Numeric iteration

Unlike languages that provide a traditional three-part `for` loop, shl uses array-based iteration.

For numeric iteration that requires a counter, a `while` loop can be used.

```shl
i := 0;

while (i < 10) {
    println(i);
    i += 1;
}
```

## Nested control flow

Control flow statements can be nested.

For example, a conditional statement can be used within a loop to filter its elements.

```shl
numbers := [1, 2, 3, 4, 5, 6];

for (number in numbers) {
    if (number % 2 == 0) {
        println(number);
    }
}
```

Output:

```text
2
4
6
```

Loops can also be nested within other loops.

```shl
for (a in [1, 2, 3]) {
    for (b in [1, 2, 3]) {
        println(a, " * ", b, " = ", a * b);
    }
}
```

## Continue statements

The `continue` statement skips the remaining statements in the current loop iteration and proceeds to the next iteration.

It can be used within both `while` and `for` loops.

### Continue in a while loop

In a `while` loop, `continue` transfers control back to the loop condition.

```shl
i := 0;

while (i < 5) {
    ++i;

    if (i == 2) {
        continue;
    }

    println(i);
}
```

Output:

```text
1
3
4
5
```

!!! warning
    Ensure that any counter or state required for the loop to terminate is updated before executing `continue`. Otherwise, the loop may run indefinitely.

### Continue in a for loop

In a `for` loop, `continue` skips to the next element of the array.

```shl
for (number in [1, 2, 3, 4, 5, 6]) {
    if (number % 2 != 0) {
        continue;
    }

    println(number);
}
```

Output:

```text
2
4
6
```

### Nested control flow

A `continue` statement applies to the innermost enclosing loop, regardless of how many conditional statements or blocks surround it.

```shl
for (a in [1, 2]) {
    for (b in [1, 2, 3]) {
        if (b == 2) {
            continue;
        }

        println(a, ": ", b);
    }
}
```

Output:

```text
1: 1
1: 3
2: 1
2: 3
```

Only the inner loop skips an iteration. The outer loop is unaffected.

### Invalid usage

A `continue` statement must appear within a loop in the current function or script. Using it outside a loop results in a semantic error.

```shl
if (true) {
    continue; # Invalid: not within a loop.
}
```

## Break statements

The `break` statement immediately terminates the innermost enclosing loop. Execution resumes with the first statement following that loop.

Unlike `continue`, which skips the remainder of the current iteration, `break` prevents any further iterations of the loop.

### Break in a while loop

```shl
i := 0;

while (i < 10) {
    i += 1;

    if (i == 5) {
        break;
    }

    println(i);
}

assert(i == 5);
```

Output:

```text
1
2
3
4
```

When `break` is executed, the remaining statements in the loop body are skipped and the loop condition is not evaluated again.

A `break` statement can also be used to terminate an unconditional loop:

```shl
i := 0;

while (true) {
    i += 1;

    if (i == 5) {
        break;
    }
}

assert(i == 5);
```

### Break in a for loop

A `break` statement terminates iteration over an array before all its elements have been visited.

```shl
for (number in [10, 20, 30, 40, 50]) {
    if (number == 30) {
        break;
    }

    println(number);
}
```

Output:

```text
10
20
```

### Nested control flow

A `break` statement can appear within nested conditional statements inside a loop. It terminates the innermost enclosing loop regardless of how many conditional blocks surround it.

When loops are nested, only the innermost enclosing loop is terminated.

```shl
for (a in [1, 2]) {
    for (b in [1, 2, 3]) {
        if (b == 3) {
            break;
        }

        println(a, ": ", b);
    }
}
```

Output:

```text
1: 1
1: 2
2: 1
2: 2
```

The outer loop continues normally after the inner loop terminates.

### Invalid usage

A `break` statement must appear within a loop in the current function or script. Using it outside a loop results in a semantic error.

```shl
if (true) {
    break; # Invalid: not within a loop.
}
```

A function cannot use `break` to terminate a loop belonging to its caller.

## Return statements

The `return` statement terminates execution of the current function, optionally returning a value to the caller.

```shl
fn absolute(value: int) -> int {
    if (value < 0) {
        return -value;
    }

    return value;
}

assert(absolute(-10) == 10);
assert(absolute(10) == 10);
```

A return statement also terminates the current function when executed from within a nested conditional statement or loop.

```shl
fn contains_negative(numbers: int[]) -> bool {
    for (number in numbers) {
        if (number < 0) {
            return true;
        }
    }

    return false;
}

assert(contains_negative([1, -2, 3]));
assert(!contains_negative([1, 2, 3]));
```

Execution resumes in the calling function or script after the function returns.

### Returning without a value

Functions that do not return a value can use `return` without an expression to terminate execution early.

```shl
fn greet(name: str) {
    if (name == "") {
        return;
    }

    println("Hello, ", name, "!");
}

greet("");
greet("Alice");
```

### Conditional returns

shl provides a concise syntax for returning from a function when a condition is satisfied.

Conditional returns can be used both with and without a return value.

#### Returning a value

```shl
fn absolute(value: int) -> int {
    return -value if (value < 0);

    return value;
}
```

The general syntax is:

```text
return expression if (condition);
```

The condition is evaluated first. If it evaluates to `true`, the return expression is evaluated and its value is returned. Otherwise, the return expression is not evaluated and execution continues with the next statement.

#### Returning without a value

Functions that do not return a value can also use a conditional return to terminate execution early.

```shl
fn foo(value: int) {
    return if (value < 0);

    println("continue execution");
}

foo(-4);
foo(4);
```

Output:

```text
continue execution
```

The general syntax is:

```text
return if (condition);
```

If the condition evaluates to `true`, execution of the current function terminates immediately. Otherwise, execution continues with the next statement.

In both forms, the condition must evaluate to a `bool`.

Conditional returns follow the same return type requirements as ordinary return statements.
