# Strings

This page demonstrates common string manipulation and text processing tasks in shl.

## Splitting and joining strings

Split a comma-separated string into individual values:

```shl
text := "apple,banana,orange";
fruits := str::split(text, ",");

for (fruit in fruits) {
    println(fruit);
}
```

Output:

```text
apple
banana
orange
```

Join an array of strings using a different delimiter:

```shl
fruits := ["apple", "banana", "orange"];

println(str::join(fruits, " | "));
```

Output:

```text
apple | banana | orange
```

## Cleaning user input

Remove surrounding whitespace before processing user input:

```shl
name := str::trim(prompt("Enter your name: "));

if (str::is_empty(name)) {
    println("A name is required");
    exit(1);
}

println("Hello, ", name, "!");
```

## Filtering strings

Use string predicates to select values that match particular criteria:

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

Multiple substrings can be checked in a single call to `str::contains()`:

```shl
message := "[ERROR] Connection failed";

if (str::contains(message, "ERROR", "Connection")) {
    println("A connection error occurred");
}
```

All supplied substrings must be present for the function to return `true`.

## Formatting strings

Use `fmt()` to construct formatted strings:

```shl
name := "Alice";
score := 95;

message := fmt("{} scored {} points", name, score);

println(message);
```

Output:

```text
Alice scored 95 points
```

Format decimal values to a specified precision:

```shl
price := 12.5;

println(fmt("Price: £{:.2f}", price));
```

Output:

```text
Price: £12.50
```

When formatting is not required, values can be passed directly to `print()` or `println()`:

```shl
name := "Alice";
score := 95;

println(name, " scored ", score, " points");
```

## Processing lines of text

Split multiline text into individual lines and ignore empty lines:

```shl
text := "apple\n\nbanana\n  \norange\n";

for (line in str::split(text, "\n")) {
    value := str::trim(line);

    if (!str::is_empty(value)) {
        println(value);
    }
}
```

Output:

```text
apple
banana
orange
```

## Parsing key-value pairs

A simple configuration entry can be represented as a key-value pair separated by an equals sign.

```shl
entries := [
    "host=localhost",
    "port=8080",
    "debug=true"
];

for (entry in entries) {
    parts := str::split(entry, "=");

    if (array::size(parts) == 2) {
        key := str::trim(parts[0]);
        value := str::trim(parts[1]);

        println(key, ": ", value);
    }
}
```

Output:

```text
host: localhost
port: 8080
debug: true
```

This example expects exactly one equals sign per entry.

## Building strings

Strings can be constructed incrementally using the `+=` operator.

```shl
names := ["Alice", "Bob", "Charlie"];

report := "Participants:\n";

for (name in names) {
    report += "- " + name + "\n";
}

print(report);
```

Output:

```text
Participants:
- Alice
- Bob
- Charlie
```

The resulting string can be printed, written to a file or supplied as input to an external process.

## Converting string values

String values can be explicitly converted to other primitive types.

```shl
port := to_int("8080");
price := to_dec("19.99");
enabled := to_bool("true");

println("Port: ", port);
println(fmt("Price: £{:.2f}", price));
println("Enabled: ", enabled);
```

Output:

```text
Port: 8080
Price: £19.99
Enabled: true
```

Invalid conversions result in runtime errors.

## Combining string operations

The following function splits a comma-separated string, removes surrounding whitespace and discards empty values:

```shl
fn parse_values(input: str) -> str[] {
    values: str[];

    for (part in str::split(input, ",")) {
        value := str::trim(part);

        if (!str::is_empty(value)) {
            array::append(ref values, value);
        }
    }

    return values;
}

values := parse_values(" apple, banana, , orange, ");

println(str::join(values, ", "));
```

Output:

```text
apple, banana, orange
```

This approach is useful when processing simple configuration values, user input or text returned by external commands. It is not intended to parse CSV files containing quoted or escaped fields.
