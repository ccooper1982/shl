# String Functions

The `str::` namespace provides functions for inspecting, splitting, joining and manipulating strings.

These functions do not modify their input strings or arrays. Operations that construct or modify strings return a new value.

String matching is case-sensitive.

## Function overview

| Function | Description |
| --- | --- |
| [`str::split()`](#strsplit) | Splits a string into an array of strings. |
| [`str::join()`](#strjoin) | Joins array elements into a string. |
| [`str::is_empty()`](#stris_empty) | Determines whether a string is empty. |
| [`str::size()`](#strsize) | Obtains the size of a string in bytes. |
| [`str::trim()`](#strtrim) | Removes leading and trailing whitespace. |
| [`str::contains()`](#strcontains) | Determines whether a string contains all specified substrings. |
| [`str::starts_with()`](#strstarts_with) | Determines whether a string begins with a specified substring. |
| [`str::ends_with()`](#strends_with) | Determines whether a string ends with a specified substring. |

## str::split()

```text
str::split(s: str, delimiter: str) -> str[]
```

Splits a string into an array of strings using a specified delimiter.

The delimiter may consist of one or more characters. Delimiters are matched literally and are not included in the resulting strings.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to split. |
| `delimiter` | A non-empty string identifying where to split the input. |

**Return value**

An array containing the resulting strings in their original order.

The following rules apply:

- An empty input string produces an empty array.
- If the delimiter is not present in a non-empty input string, the resulting array contains the original string as its only element.
- Consecutive delimiters produce empty elements.
- Leading and trailing delimiters produce empty elements at the beginning and end of the array, respectively.

**Error behaviour**

A runtime error occurs if the delimiter is an empty string.

**Examples**

Splitting a comma-separated string:

```shl
values := str::split("Alice,Bob,Charlie", ",");

assert(values == ["Alice", "Bob", "Charlie"]);
```

Splitting using a multi-character delimiter:

```shl
values := str::split("one::two::three", "::");

assert(values == ["one", "two", "three"]);
```

Empty fields are preserved:

```shl
assert(str::split("a,,b", ",") == ["a", "", "b"]);
assert(str::split(",a,", ",") == ["", "a", ""]);
```

When the delimiter is not present:

```shl
assert(str::split("hello", ",") == ["hello"]);
```

Splitting an empty string:

```shl
assert(array::is_empty(str::split("", ",")));
```

Splitting command output into individual lines:

```shl
result := exec(proc("seq", "1", "3"), true);

assert(exec::success(result));

lines := str::split(exec::stdout(result), "\n");

assert(lines == ["1", "2", "3"]);
```

!!! note
    `str::split()` performs literal delimiter matching. It does not interpret regular expressions or apply special rules for quoted fields.

## str::join()

```text
str::join(values: str[] | int[] | dec[] | bool[], delimiter: str) -> str
```

Constructs a string by joining the elements of an array using a specified delimiter.

Non-string elements are converted to their string representations before being joined.

**Parameters**

| Parameter | Description |
| --- | --- |
| `values` | An array of strings, integers, decimals or Booleans. |
| `delimiter` | The string inserted between consecutive elements. |

**Return value**

A string containing the array elements in their original order, separated by the delimiter.

The delimiter is not inserted before the first element or after the last element.

An empty array produces an empty string. An empty delimiter joins the elements directly without inserting a separator.

**Error behaviour**

Unsupported array element types are rejected during semantic analysis.

Arrays of processes, pipelines and execution results cannot be joined.

**Examples**

Joining strings:

```shl
names := ["Alice", "Bob", "Charlie"];

assert(str::join(names, ", ") == "Alice, Bob, Charlie");
```

Joining integers:

```shl
numbers := [10, 20, 30];

assert(str::join(numbers, ":") == "10:20:30");
```

Joining Boolean values:

```shl
values := [true, false, true];

assert(str::join(values, ",") == "true,false,true");
```

Joining without a delimiter:

```shl
assert(str::join(["a", "b", "c"], "") == "abc");
```

Joining an empty array:

```shl
values: str[];

assert(str::join(values, ",") == "");
```

Constructing multiline text:

```shl
lines := ["First line", "Second line", "Third line"];

text := str::join(lines, "\n");

println(text);
```

Output:

```text
First line
Second line
Third line
```

!!! note
    `str::join()` does not append a trailing delimiter. When constructing newline-terminated input for an external process, append a newline explicitly if required.

## str::is_empty()

```text
str::is_empty(s: str) -> bool
```

Determines whether a string contains no bytes.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to inspect. |

**Return value**

Returns `true` if the string is empty. Otherwise, returns `false`.

A string containing only whitespace is not considered empty.

**Examples**

```shl
assert(str::is_empty(""));
assert(!str::is_empty("hello"));
assert(!str::is_empty(" "));
assert(!str::is_empty("\n"));
```

To determine whether a string is empty or contains only whitespace, combine `str::is_empty()` with `str::trim()`.

```shl
input := "   \t  ";

assert(str::is_empty(str::trim(input)));
```

## str::size()

```text
str::size(s: str) -> int
```

Obtains the size of a string.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to inspect. |

**Return value**

The number of bytes contained in the string.

An empty string has a size of zero.

**Examples**

```shl
assert(str::size("") == 0);
assert(str::size("hello") == 5);
assert(str::size("hello world") == 11);
assert(str::size("a\nb") == 3);
```

Checking the size of command output:

```shl
result := exec(proc("uname", "-s"), true);

assert(exec::success(result));

output := exec::stdout(result);

println("Output size: ", str::size(output), " bytes");
```

!!! important "String size and Unicode"
    `str::size()` returns the number of bytes, not the number of Unicode characters. A character encoded using multiple UTF-8 bytes contributes more than one byte to the returned size.

## str::trim()

```text
str::trim(s: str) -> str
```

Removes leading and trailing whitespace from a string.

Whitespace within the string is preserved.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to trim. |

**Return value**

A new string with leading and trailing whitespace removed.

An empty string, or a string containing only whitespace, produces an empty string.

**Examples**

```shl
assert(str::trim("  hello  ") == "hello");
assert(str::trim("\t hello\n") == "hello");
assert(str::trim("  hello world  ") == "hello world");
assert(str::trim("hello  world") == "hello  world");
assert(str::trim("   ") == "");
assert(str::trim("") == "");
```

The original string is not modified.

```shl
original := "  hello  ";
trimmed := str::trim(original);

assert(original == "  hello  ");
assert(trimmed == "hello");
```

Trimming user input:

```shl
name := str::trim(prompt("Enter your name: "));

if (str::is_empty(name)) {
    println("A name is required.");
    exit(1);
}

println("Hello, ", name, "!");
```

## str::contains()

```text
str::contains(s: str, values: str...) -> bool
```

Determines whether a string contains all specified substrings.

At least one substring must be supplied.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to search. |
| `values` | One or more substrings to search for. |

**Return value**

Returns `true` if every supplied substring occurs within the string. Otherwise, returns `false`.

Substrings are matched literally and independently. They do not need to appear in the order in which they are supplied.

An empty substring is considered to be present in any string, including an empty string.

**Examples**

Searching for a single substring:

```shl
assert(str::contains("hello world", "hello"));
assert(str::contains("hello world", "world"));
assert(!str::contains("hello world", "goodbye"));
```

Searching for multiple substrings:

```shl
assert(str::contains("hello world", "hello", "world"));
assert(str::contains("hello world", "world", "hello"));

assert(!str::contains("hello world", "hello", "goodbye"));
```

Matching is case-sensitive:

```shl
assert(!str::contains("Hello", "hello"));
```

Searching for an empty substring:

```shl
assert(str::contains("hello", ""));
assert(str::contains("", ""));
assert(!str::contains("", "hello"));
```

Searching command output:

```shl
result := exec(proc("uname", "-s"), true);

assert(exec::success(result));

if (str::contains(exec::stdout(result), "Linux")) {
    println("Running on Linux.");
}
```

!!! note
    When multiple substrings are supplied, all of them must be present. To determine whether any one of several substrings is present, combine individual calls using the logical OR operator (`||`).

```shl
message := "Warning: disk space is low";

if (str::contains(message, "Error") ||
    str::contains(message, "Warning")) {
    println(message);
}
```

## str::starts_with()

```text
str::starts_with(s: str, value: str) -> bool
```

Determines whether a string begins with a specified substring.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to inspect. |
| `value` | The prefix to match. |

**Return value**

Returns `true` if the string begins with the specified prefix. Otherwise, returns `false`.

Matching is case-sensitive.

An empty prefix matches any string, including an empty string.

**Examples**

```shl
assert(str::starts_with("hello world", "hello"));
assert(!str::starts_with("hello world", "world"));
assert(!str::starts_with("Hello", "hello"));

assert(str::starts_with("hello", ""));
assert(str::starts_with("", ""));
```

Identifying comment lines:

```shl
lines := ["# Configuration", "enabled=true", "# End"];

for (line in lines) {
    if (str::starts_with(line, "#")) {
        println("Comment: ", line);
    }
}
```

## str::ends_with()

```text
str::ends_with(s: str, value: str) -> bool
```

Determines whether a string ends with a specified substring.

**Parameters**

| Parameter | Description |
| --- | --- |
| `s` | The string to inspect. |
| `value` | The suffix to match. |

**Return value**

Returns `true` if the string ends with the specified suffix. Otherwise, returns `false`.

Matching is case-sensitive.

An empty suffix matches any string, including an empty string.

**Examples**

```shl
assert(str::ends_with("hello world", "world"));
assert(!str::ends_with("hello world", "hello"));
assert(!str::ends_with("README.MD", ".md"));

assert(str::ends_with("hello", ""));
assert(str::ends_with("", ""));
```

Identifying filenames with a particular suffix:

```shl
files := ["main.cpp", "main.hpp", "README.md", "test.cpp"];

for (file in files) {
    if (str::ends_with(file, ".cpp")) {
        println(file);
    }
}
```

Output:

```text
main.cpp
test.cpp
```

Suffix matching also supports compound extensions:

```shl
assert(str::ends_with("archive.tar.gz", ".tar.gz"));
```

## Practical example

The following script processes multiline configuration text, removing surrounding whitespace and ignoring empty lines and comments.

```shl
#!/usr/bin/env shl

input := "# Configuration\n\n  name=Alice  \n  enabled=true\n# End\n";

lines := str::split(input, "\n");

settings: str[];

for (line in lines) {
    value := str::trim(line);

    if (!str::is_empty(value) &&
        !str::starts_with(value, "#")) {
        array::append(ref settings, value);
    }
}

println("Found ", array::size(settings), " settings:");
println(str::join(settings, "\n"));
```

Output:

```text
Found 2 settings:
name=Alice
enabled=true
```

## Further reading

- [Types and Variables](../language/types_variables.md)
- [Core Functions](core.md)
- [Array Functions](arrays.md)
- [Working with Strings](../examples/strings.md)
