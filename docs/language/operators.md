# Operators

shl provides operators for arithmetic, comparison, regular expression matching, logical operations, assignment, conditional expressions and constructing process pipelines.

The validity of an operator depends on the types of its operands.

## Arithmetic operators

Arithmetic operators perform operations on numeric values.

| Operator | Description | Example |
| --- | --- | --- |
| `+` | Addition | `a + b` |
| `-` | Subtraction | `a - b` |
| `*` | Multiplication | `a * b` |
| `/` | Division | `a / b` |
| `%` | Remainder | `a % b` |

```shl
a := 10;
b := 3;

assert(a + b == 13);
assert(a - b == 7);
assert(a * b == 30);
assert(a / b == 3);
assert(a % b == 1);
```

Division between two integers produces an integer result.

Floating-point arithmetic can be performed using the `dec` type:

```shl
a := 10.0;
b := 4.0;

assert(a / b == 2.5);
```

## String concatenation

The `+` operator can be used to concatenate strings.

```shl
first := "Hello";
second := "World";

message := first + ", " + second + "!";

assert(message == "Hello, World!");
```

## Comparison operators

Comparison operators compare two values and produce a `bool` result.

| Operator | Description |
| --- | --- |
| `==` | Equal to |
| `!=` | Not equal to |
| `<` | Less than |
| `<=` | Less than or equal to |
| `>` | Greater than |
| `>=` | Greater than or equal to |

```shl
a := 10;
b := 20;

assert(a != b);
assert(a < b);
assert(b >= a);
assert(a == 10);
```

Equality operators can also be used to compare strings and arrays.

```shl
assert("hello" == "hello");
assert("hello" != "world");

assert([1, 2, 3] == [1, 2, 3]);
assert([1, 2, 3] != [3, 2, 1]);
```

Array equality compares the contents of the arrays, including the order of their elements.

## Regular expression matching

The `=~` operator searches a string for a match against a regular expression and returns a `bool`.

| Operator | Description | Example |
| --- | --- | --- |
| `=~` | Regular expression search | `value =~ pattern` |

Both operands must be of type `str`. The left-hand operand is the string to search, and the right-hand operand is the regular expression.

Regular expressions use ECMAScript syntax and are case-sensitive by default.

```shl
assert("hello world" =~ "world");
assert("abc123" =~ "[0-9]+");
assert(!("hello" =~ "[0-9]+"));
```

### Matching an entire string

The operator searches for a match anywhere in the string. Use the `^` and `$` anchors to match from the beginning to the end of the string.

```shl
filename := "report_2026.txt";

if (filename =~ "^report_[0-9]+[.]txt$") {
    println("Found report");
}
```

### Using regular expressions in conditions

The result of `=~` can be used wherever a Boolean expression is accepted.

For example, a single regular expression can match multiple file extensions:

```shl
files := path::list(".", true);
assert(error_code() == 0, error_message());

for (file in files) {
    if (path::is_file(file) && file =~ "[.](c|cpp|h|hpp)$") {
        println(file);
    }
}
```

The pattern can also be supplied through a variable or another string expression:

```shl
pattern := "[0-9]+";
matched := "abc123" =~ pattern;

assert(matched);
```

### Precedence and error behaviour

The `=~` operator has the same precedence as `==` and `!=` and is left-associative.

- Non-string operands result in a semantic error.
- An invalid regular expression results in a runtime error when evaluated.
- An unsuccessful match returns `false`; it is not an error.

The operator respects short-circuit evaluation when used with logical operators.

The operator returns only a Boolean result. It does not return matched substrings or capture groups, or modify either operand.

## Logical operators

Logical operators operate on Boolean values.

| Operator | Description |
| --- | --- |
| `&&` | Logical AND |
| `\|\|` | Logical OR |
| `!` | Logical NOT |

```shl
a := true;
b := false;

assert(!(a && b));
assert(a || b);
assert(!b);
```

### Short-circuit evaluation

The `&&` and `||` operators use short-circuit evaluation.

- For `&&`, the right-hand operand is not evaluated if the left-hand operand is `false`.
- For `||`, the right-hand operand is not evaluated if the left-hand operand is `true`.

This allows expressions to safely depend on preceding conditions.

```shl
numbers := [10, 20, 30];

if (!array::is_empty(numbers) && numbers[0] == 10) {
    println("The first element is 10.");
}
```

If the array is empty, the indexing expression is not evaluated.

## Unary operators

Unary operators operate on a single operand.

| Operator | Description | Example |
| --- | --- | --- |
| `-` | Arithmetic negation | `-value` |
| `!` | Logical negation | `!condition` |

```shl
value := 10;
enabled := true;

assert(-value == -10);
assert(!enabled == false);
```

## Assignment operators

Assignment operators modify the value of an existing variable.

| Operator | Description |
| --- | --- |
| `=` | Assignment |
| `+=` | Addition assignment |
| `-=` | Subtraction assignment |

```shl
count := 10;

count += 5;
count -= 2;

assert(count == 13);

count = 0;

assert(count == 0);
```

The `+=` operator also supports string concatenation.

```shl
message := "Hello";
message += ", World!";

assert(message == "Hello, World!");
```

Assignments are statements, not expressions. Consequently, chained assignments are not supported.

```shl
a := 1;
b := 2;
c := 3;

a = b = c; # Invalid.
```

The `:=` operator declares a new variable with an inferred type. It does not assign to an existing variable.

See [Types and Variables](types_variables.md) for further information.

## Conditional operator

The conditional operator, also known as the ternary operator, selects one of two expressions based on a Boolean condition.

Its syntax is:

```text
condition ? true_expression : false_expression
```

For example:

```shl
age := 25;
category := age >= 18 ? "Adult" : "Child";

println(category);
```

The condition must be a `bool`, and both result expressions must have the same type.

Only the selected result expression is evaluated.
