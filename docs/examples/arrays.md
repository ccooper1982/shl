# Working with arrays

Arrays are useful for collecting, filtering and organising values. This page demonstrates common array operations and how they can be combined to perform practical tasks.

## Collecting values

An initially empty array can be populated using `array::append()`.

```shl
names: str[];

array::append(ref names, "Alice");
array::append(ref names, "Bob", "Charlie");

for (name in names) {
    println(name);
}
```

Output:

```text
Alice
Bob
Charlie
```

Multiple values can be appended in a single call.

## Combining arrays

Append the contents of one or more arrays to another array:

```shl
first := ["apple", "banana"];
second := ["orange", "pear"];

array::append(ref first, second, "grape");

println(str::join(first, ", "));
```

Output:

```text
apple, banana, orange, pear, grape
```

The elements are appended in the order supplied. The `second` array remains unchanged.

## Filtering values

Construct a new array containing only values that satisfy a condition:

```shl
numbers := [3, 8, 12, 5, 20, 7];
filtered: int[];

for (number in numbers) {
    if (number >= 10) {
        array::append(ref filtered, number);
    }
}

println(str::join(filtered, ", "));
```

Output:

```text
12, 20
```

The original array remains unchanged.

The same approach can be used to filter strings:

```shl
files := ["main.cpp", "main.hpp", "README.md", "test.cpp"];
sources: str[];

for (file in files) {
    if (str::ends_with(file, ".cpp")) {
        array::append(ref sources, file);
    }
}

println(str::join(sources, ", "));
```

Output:

```text
main.cpp, test.cpp
```

## Removing values

Use `array::remove()` to remove all occurrences of specified values:

```shl
names := ["Alice", "Bob", "Charlie", "Bob", "David"];

array::remove(ref names, "Bob", "David");

println(str::join(names, ", "));
```

Output:

```text
Alice, Charlie
```

Values can also be removed by their position using `array::remove_at()`:

```shl
numbers := [10, 20, 30, 40, 50];

array::remove_at(ref numbers, 1, 2);

println(str::join(numbers, ", "));
```

Output:

```text
10, 40, 50
```

Negative indices are useful when removing elements from the end of an array:

```shl
numbers := [10, 20, 30];

array::remove_at(ref numbers, -1);

println(str::join(numbers, ", "));
```

Output:

```text
10, 20
```


## Sorting values

Arrays can be sorted in ascending or descending order:

```shl
numbers := [42, 7, 19, 3, 12];

array::sort(ref numbers);

println(str::join(numbers, ", "));

array::sort(ref numbers, false);

println(str::join(numbers, ", "));
```

Output:

```text
3, 7, 12, 19, 42
42, 19, 12, 7, 3
```

Sorting modifies the supplied array.

To retain the original ordering, create a copy before sorting:

```shl
names := ["Charlie", "Alice", "Bob"];

sorted := names;
array::sort(ref sorted);

println("Original: ", str::join(names, ", "));
println("Sorted:   ", str::join(sorted, ", "));
```

Output:

```text
Original: Charlie, Alice, Bob
Sorted:   Alice, Bob, Charlie
```

## Checking for required values

Use `array::contains()` to check whether an array contains one or more values:

```shl
features := ["network", "logging", "storage"];

if (array::contains(features, "network", "logging")) {
    println("Required features are available");
}
```

All supplied values must be present.

An array of required values can also be supplied:

```shl
available := ["read", "write", "execute"];
required := ["read", "write"];

if (!array::contains(available, required)) {
    println("Required permissions are missing");
    exit(1);
}

println("All required permissions are available");
```

## Removing duplicate values

Use `array::contains()` to avoid appending values that have already been collected:

```shl
names := ["Alice", "Bob", "Alice", "Charlie", "Bob"];
unique: str[];

for (name in names) {
    if (!array::contains(unique, name)) {
        array::append(ref unique, name);
    }
}

println(str::join(unique, ", "));
```

Output:

```text
Alice, Bob, Charlie
```

This preserves the order in which values first appear.

The operation can be placed in a reusable function:

```shl
fn unique_values(values: str[]) -> str[] {
    result: str[];

    for (value in values) {
        if (!array::contains(result, value)) {
            array::append(ref result, value);
        }
    }

    return result;
}

names := unique_values(["Alice", "Bob", "Alice"]);

println(str::join(names, ", "));
```

## Finding common values

Use `array::intersect()` to find values that appear in both arrays:

```shl
installed := ["git", "clang", "meson", "ninja"];
required := ["clang", "meson", "cmake"];

common := array::intersect(required, installed);

println(str::join(common, ", "));
```

Output:

```text
clang, meson
```

The resulting array contains unique common values, preserving their order from the first array.

Neither input array is modified.

## Finding missing values

Combine iteration and membership checks to determine which required values are missing:

```shl
installed := ["git", "clang", "ninja"];
required := ["clang", "meson", "ninja", "cmake"];

missing: str[];

for (name in required) {
    if (!array::contains(installed, name)) {
        array::append(ref missing, name);
    }
}

if (array::is_empty(missing)) {
    println("All requirements are satisfied");
}
else {
    println("Missing: ", str::join(missing, ", "));
}
```

Output:

```text
Missing: meson, cmake
```


## Using negative indices

Negative indices refer to positions relative to the end of an array.

For an array containing five elements:

| Value | Positive index | Negative index |
|---|---:|---:|
| 10 | 0 | -5 |
| 20 | 1 | -4 |
| 30 | 2 | -3 |
| 40 | 3 | -2 |
| 50 | 4 | -1 |

An index of `-1` refers to the last element, `-2` refers to the second-to-last element, and so on.

Remove the last element:

```shl
numbers := [10, 20, 30, 40, 50];

array::remove_at(ref numbers, -1);

println(str::join(numbers, ", "));
```

Output:

```text
10, 20, 30, 40
```

When a count is supplied, elements are removed forwards from the resolved index, not backwards.

```shl
numbers := [10, 20, 30, 40, 50];

array::remove_at(ref numbers, -3, 2);

println(str::join(numbers, ", "));
```

Output:

```text
10, 20, 50
```

Here, `-3` resolves to index `2`. Two elements are removed, starting at that position.

If the count exceeds the number of remaining elements, removal stops at the end of the array.

An index outside the bounds of the array results in a runtime error. Negative indices do not wrap around repeatedly.

## Calculating totals

Arrays of numeric values can be processed using a loop:

```shl
numbers := [10, 20, 30, 40, 50];
total := 0;

for (number in numbers) {
    total += number;
}

println("Count: ", array::size(numbers));
println("Total: ", total);

if (!array::is_empty(numbers)) {
    average := to_dec(total) / to_dec(array::size(numbers));

    println(fmt("Average: {:.2f}", average));
}
```

Output:

```text
Count: 5
Total: 150
Average: 30.00
```

Explicit conversion to `dec` ensures that the average is calculated using decimal arithmetic rather than integer division.

## Combining array operations

The following example processes a list of filenames, selects C++ source files, removes duplicates and sorts the resulting array:

```shl
files := [
    "test.cpp",
    "README.md",
    "main.cpp",
    "common.hpp",
    "test.cpp",
    "utils.cpp"
];

sources: str[];

for (file in files) {
    if (str::ends_with(file, ".cpp") &&
        !array::contains(sources, file)) {
        array::append(ref sources, file);
    }
}

array::sort(ref sources);

println("Found ", array::size(sources), " source files:");

for (source in sources) {
    println("  ", source);
}
```

Output:

```text
Found 3 source files:
  main.cpp
  test.cpp
  utils.cpp
```

This pattern is useful when preparing collections of filenames, processing configuration values or organising data returned by external commands.
