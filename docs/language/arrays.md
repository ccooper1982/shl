# Arrays

An array is an ordered collection of values of the same type.

Arrays are useful for working with collections of filenames, command arguments, strings, numbers and other related values.

## Creating arrays

An array can be created by specifying a comma-separated list of values enclosed in square brackets.

```shl
numbers := [10, 20, 30];
names := ["Alice", "Bob", "Charlie"];
```

The element type is inferred from the supplied values.

Alternatively, the array type can be explicitly specified by appending `[]` to the element type.

```shl
numbers: int[] = [10, 20, 30];
names: str[] = ["Alice", "Bob", "Charlie"];
```

Arrays are homogeneous, meaning that all elements must have the same type.

```shl
numbers := [10, 20, "Hello"]; # Invalid.
```

## Empty arrays

An empty array can be created by defining a variable with an explicit array type.

```shl
numbers: int[];
names: str[];
```

An existing array can also be assigned an empty array.

```shl
numbers := [1, 2, 3];

numbers = [];

assert(array::is_empty(numbers));
```

!!! important "Type inference"
    The element type cannot be inferred from an empty array literal. Consequently, `numbers := [];` is invalid because the compiler cannot determine the element type.

## Accessing elements

Individual array elements are accessed by specifying an index enclosed in square brackets.

Array indices start at zero.

```shl
names := ["Alice", "Bob", "Charlie"];

assert(names[0] == "Alice");
assert(names[1] == "Bob");
assert(names[2] == "Charlie");
```

An index can be any expression that evaluates to an `int`.

```shl
numbers := [10, 20, 30, 40];

index := 1;

assert(numbers[index] == 20);
assert(numbers[index + 1] == 30);
```

## Negative indices

Negative indices allow elements to be accessed relative to the end of an array.

An index of `-1` refers to the last element, `-2` refers to the second-to-last element, and so on.

```shl
numbers := [10, 20, 30, 40];

assert(numbers[-1] == 40);
assert(numbers[-2] == 30);
assert(numbers[-4] == 10);
```

This is particularly useful when accessing the last element of an array without first determining its size.

```shl
fn last_or_default(numbers: int[], fallback: int) -> int {
    return fallback if (array::is_empty(numbers));

    return numbers[-1];
}
```

## Bounds checking

Array accesses are checked at runtime.

Attempting to access an element outside the bounds of an array results in a runtime error.

```shl
numbers := [10, 20, 30];

println(numbers[3]); # Runtime error.
```

Negative indices are also subject to bounds checking.

```shl
numbers := [10, 20, 30];

println(numbers[-4]); # Runtime error.
```

!!! warning "Empty arrays"
    Accessing any element of an empty array results in a runtime error. Use `array::is_empty()` or `array::size()` when the contents of an array are not known in advance.

## Array size

The number of elements in an array can be obtained using `array::size()`.

```shl
numbers := [10, 20, 30];

assert(array::size(numbers) == 3);
```

The `array::is_empty()` function determines whether an array contains any elements.

```shl
numbers: int[];

assert(array::is_empty(numbers));
assert(array::size(numbers) == 0);
```

## Iterating over arrays

The `for` statement allows each element of an array to be visited in order.

```shl
names := ["Alice", "Bob", "Charlie"];

for (name in names) {
    println(name);
}
```

The type of the iteration variable is inferred from the array's element type.

Arrays can also be iterated over using an index and a `while` statement.

```shl
names := ["Alice", "Bob", "Charlie"];

index := 0;

while (index < array::size(names)) {
    println(index, ": ", names[index]);
    index += 1;
}
```

Use a `for` statement when the index itself is not required.

See [Control Flow](control_flow.md) for further information.

## Modifying arrays

Arrays can grow and shrink during execution.

The standard library provides functions for adding, removing and rearranging elements.

### Appending elements

The `array::append()` function appends one or more elements to an existing array.

```shl
numbers := [1, 2, 3];

array::append(ref numbers, 4, 5);

assert(numbers == [1, 2, 3, 4, 5]);
```

Entire arrays can also be appended.

```shl
numbers := [1, 2];
additional := [3, 4];

array::append(ref numbers, additional);

assert(numbers == [1, 2, 3, 4]);
```

### Removing elements

The `array::remove()` function removes matching elements from an array.

```shl
numbers := [1, 2, 3, 2, 4];

array::remove(ref numbers, 2);

assert(numbers == [1, 3, 4]);
```

Elements can also be removed by index using `array::remove_at()`.

```shl
names := ["Alice", "Bob", "Charlie"];

array::remove_at(ref names, 1);

assert(names == ["Alice", "Charlie"]);
```

### Sorting elements

The `array::sort()` function sorts an array in place.

```shl
numbers := [30, 10, 20];

array::sort(ref numbers);

assert(numbers == [10, 20, 30]);
```

An optional Boolean argument specifies whether the array should be sorted in ascending order.

```shl
array::sort(ref numbers, false);

assert(numbers == [30, 20, 10]);
```

!!! note
    Functions that modify an existing array require the array to be passed by reference using the `ref` keyword.

See [Reference Parameters](references.md) for further information.

## Comparing arrays

Arrays can be compared using the equality (`==`) and inequality (`!=`) operators.

Two arrays are equal when they contain the same elements in the same order.

```shl
assert([1, 2, 3] == [1, 2, 3]);
assert([1, 2, 3] != [3, 2, 1]);
assert([1, 2, 3] != [1, 2]);

assert(["Alice", "Bob"] == ["Alice", "Bob"]);
```

Array equality compares the contents of the arrays, rather than their identity.

## Copying arrays

Arrays have value semantics.

Assigning an array to another variable creates an independent value. Modifying one array does not affect the other.

```shl
original := [1, 2, 3];
copy := original;

array::append(ref copy, 4);

assert(original == [1, 2, 3]);
assert(copy == [1, 2, 3, 4]);
```

This behaviour also applies when passing arrays to functions by value.

## Passing arrays to functions

Functions can accept arrays as parameters and return arrays as results.

```shl
fn sum(numbers: int[]) -> int {
    total := 0;

    for (number in numbers) {
        total += number;
    }

    return total;
}

assert(sum([10, 20, 30]) == 60);
```

A reference parameter can be used when a function needs to modify the caller's array.

```shl
fn append_unique(numbers: ref int[], value: int) {
    return if (array::contains(numbers, value));

    array::append(ref numbers, value);
}

numbers := [1, 2, 3];

append_unique(ref numbers, 2);
append_unique(ref numbers, 4);

assert(numbers == [1, 2, 3, 4]);
```

## Working with strings and arrays

The standard library provides functions for converting between strings and arrays.

The `str::split()` function splits a string into an array of strings using a specified delimiter.

```shl
names := str::split("Alice,Bob,Charlie", ",");

assert(names == ["Alice", "Bob", "Charlie"]);
```

The `str::join()` function combines array elements into a single string, inserting a specified delimiter between each element.

```shl
names := ["Alice", "Bob", "Charlie"];

result := str::join(names, ", ");

assert(result == "Alice, Bob, Charlie");
```

These functions are particularly useful when processing command output and delimited text.

## Practical example

The following example obtains a list of C++ source files in the current directory and sorts them before displaying their names.

```shl
files := path::list_ext(".", ".cpp");

array::sort(ref files);

println("Found ", array::size(files), " C++ source files.");

for (file in files) {
    println("  ", file);
}
```

Arrays provide a convenient way to collect, manipulate and iterate over values without manually managing memory or storage capacity.

## Further reading

- [Types and Variables](types_variables.md)
- [Reference Parameters](references.md)
- [Array Functions](../stdlib/arrays.md)
- [String Functions](../stdlib/strings.md)
- [Working with Arrays](../examples/arrays.md)
