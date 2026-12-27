# Working with pipelines

Pipelines allow external processes to be combined so that the standard output of one process becomes the standard input of the next.

In shl, processes and pipelines are values. They can be stored in variables, passed to functions and executed multiple times.

## Executing a command

Use `proc()` to construct a process and `exec()` to execute it.

```shl
result := exec(proc("uname", "-s"));

println(exec::stdout_trim(result));
```

Example output:

```text
Linux
```

Constructing a process does not execute it:

```shl
# proc() does not execute
command := proc("uname", "-s");

# calling exec() executes the pipeline/process
result := exec(command);

println(exec::stdout_trim(result));
```

## Passing command arguments

Each argument is supplied separately when constructing a process.

```shl
file := "My Document.txt";

result := exec(proc("wc", "-l", "--", file));

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

print(exec::stdout(result));
```

The filename is passed as a single argument, even though it contains spaces.

Unlike a traditional shell command string, arguments do not undergo shell word splitting, wildcard expansion or variable expansion.

This makes it straightforward to construct commands using values determined at runtime.

## Constructing a pipeline

Use the `|` operator to connect processes.

```shl
pipeline := proc("ls", "-1") | proc("sort");

result := exec(pipeline);

print(exec::stdout(result));
```

The standard output of `ls` is supplied to the standard input of `sort`.

Only the standard output of the final process is captured.

Pipelines can contain more than two processes:

```shl
pipeline := proc("ls", "-1")
          | proc("sort")
          | proc("wc", "-l");

result := exec(pipeline, true);

println("Entries listed: ", exec::stdout(result));
```

## Supplying input

A string can be supplied as input to a process or pipeline.

```shl
input := "Charlie\nAlice\nBob\n";

result := exec(input, proc("sort"));

print(exec::stdout(result));
```

Output:

```text
Alice
Bob
Charlie
```

The input is supplied to the first process in the pipeline.

No newline is added automatically. Include any required line separators in the input string.

## Sorting and removing duplicates

Combine `sort` and `uniq` to organise a collection of values.

```shl
names := ["Charlie", "Alice", "Bob", "Alice", "Charlie"];

input := str::join(names, "\n") + "\n";

pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline, true);

println(exec::stdout(result));
```

Output:

```text
Alice
Bob
Charlie
```

This example converts an array into newline-separated text, processes it using external commands and captures the resulting output.

## Counting occurrences

The `uniq` executable can count adjacent occurrences of identical lines. Sorting the input first groups identical values together.

```shl
words := [
    "apple",
    "banana",
    "apple",
    "orange",
    "banana",
    "apple"
];

input := str::join(words, "\n") + "\n";

pipeline := proc("sort")
          | proc("uniq", "-c")
          | proc("sort", "-nr");

result := exec(input, pipeline);

print(exec::stdout(result));
```

Example output:

```text
      3 apple
      2 banana
      1 orange
```

The pipeline performs three operations:

1. Sorts the input to group identical values.
2. Counts occurrences of each value.
3. Sorts the resulting counts in descending numeric order.

## Reusing pipelines

A pipeline can be constructed once and executed with different inputs.

```shl
pipeline := proc("sort") | proc("uniq");

first := exec("banana\napple\nbanana\n", pipeline, true);
second := exec("pear\norange\npear\n", pipeline, true);

println("First collection:");
println(exec::stdout(first));

println("Second collection:");
println(exec::stdout(second));
```

Output:

```text
First collection:
apple
banana
Second collection:
orange
pear
```

Each call to `exec()` starts a new set of processes. The pipeline itself remains unchanged.

## Extending pipelines

An existing pipeline can be combined with another process to perform additional operations.

```shl
input := "Charlie\nAlice\nBob\nAlice\n";

unique := proc("sort") | proc("uniq");
count := unique | proc("wc", "-l");

result := exec(input, unique, true);

println("Unique names:");
println(exec::stdout(result));

result = exec(input, count, true);

println("Number of unique names: ", str::trim(exec::stdout(result)));
```

Output:

```text
Unique names:
Alice
Bob
Charlie
Number of unique names: 3
```

The original pipeline can still be executed independently.

## Converting output into arrays

Captured standard output is a string. Use string functions to convert it into an array for further processing within shl.

```shl
input := "Charlie\nAlice\nBob\nAlice\n";

result := exec(input, proc("sort") | proc("uniq"), true);

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

if (!exec::success(result)) {
    println("Pipeline failed");
    exit(1);
}

names := str::split(exec::stdout(result), "\n");

println("Found ", array::size(names), " unique names:");

for (name in names) {
    println("  ", name);
}
```

Output:

```text
Found 3 unique names:
  Alice
  Bob
  Charlie
```

External commands can perform text processing while shl handles subsequent iteration, filtering and control flow.

## Converting output into numeric values

Captured output can also be converted into numeric values.

```shl
input := "apple\nbanana\norange\n";

result := exec(input, proc("wc", "-l"));

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

if (!exec::success(result)) {
    println("Unable to count lines");
    exit(1);
}

count := to_int(str::trim(exec::stdout(result)));

println("Line count: ", count);
```

Output:

```text
Line count: 3
```

The output is trimmed before conversion because external commands may include surrounding whitespace.

## Checking executable availability

Scripts that depend on external executables can check whether those executables are available before constructing a pipeline.

```shl
required := ["sort", "uniq", "wc"];
missing: str[];

for (name in required) {
    if (!proc::exists(name)) {
        array::append(ref missing, name);
    }
}

if (!array::is_empty(missing)) {
    println("Missing executables: ", str::join(missing, ", "));
    exit(1);
}

println("All required executables are available");
```

This is useful when distributing scripts that depend on external utilities.

An executable being available does not guarantee that it can be started successfully. Execution errors should still be handled.

## Handling execution errors

There is a distinction between an operating system failure and a process returning a non-zero exit code.

```shl
result := exec(proc("grep", "-q", "hello", "example.txt"));

if (error_code() != 0) {
    println("Unable to execute grep: ", error_message());
    exit(1);
}

status := exec::exit_code(result);

if (status == 0) {
    println("Match found");
}
else {
    if (status == 1) {
        println("No match found");
    }
    else {
        println("grep failed with exit code ", status);
        exit(1);
    }
}
```

In this example, a `grep` exit code of `1` indicates that no matching lines were found. It does not indicate that the executable failed to start.

The meaning of a non-zero exit code depends on the executable.

## Pipeline exit codes

The exit code of a pipeline is determined by its final process.

```shl
result := exec(proc("false") | proc("true"));

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

println("Success: ", exec::success(result));
println("Exit code: ", exec::exit_code(result));
```

Output:

```text
Success: true
Exit code: 0
```

Although the first process returns a non-zero exit code, the final process succeeds.

A successful pipeline result does not necessarily indicate that every process in the pipeline succeeded.

## Writing pipeline output to a file

Captured output can be written directly to a file using the filesystem functions.

```shl
names := ["Charlie", "Alice", "Bob", "Alice"];
input := str::join(names, "\n") + "\n";

pipeline := proc("sort") | proc("uniq");

result := exec(input, pipeline);

if (error_code() != 0) {
    println("Execution failed: ", error_message());
    exit(1);
}

if (!exec::success(result)) {
    println("Pipeline failed");
    exit(1);
}

if (!file::write("sorted-names.txt", exec::stdout(result))) {
    println("Unable to write file: ", error_message());
    exit(1);
}

println("Output written to sorted-names.txt");
```

The captured output is not trimmed, preserving the trailing newline in the generated file.

Any existing contents of `sorted-names.txt` are replaced.

## Encapsulating pipelines in functions

Frequently used pipelines can be encapsulated in functions.

The following function accepts an array of strings, sorts its values and removes duplicates using external commands.

```shl
fn sorted_unique(values: str[]) -> str[] {
    if (array::is_empty(values)) {
        return values;
    }

    input := str::join(values, "\n") + "\n";
    pipeline := proc("sort") | proc("uniq");

    result := exec(input, pipeline, true);

    if (error_code() != 0) {
        println("Execution failed: ", error_message());
        exit(1);
    }

    if (!exec::success(result)) {
        println("Pipeline failed: ", exec::exit_code(result));
        exit(1);
    }

    return str::split(exec::stdout(result), "\n");
}

names := sorted_unique(["Charlie", "Alice", "Bob", "Alice"]);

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

This function is intended for non-empty string values that contain no embedded newlines or trailing whitespace. The external commands operate on lines of text rather than individual array elements.

## Choosing between native functions and external commands

Not every operation requires an external process.

For example, sorting an array can be performed directly within shl:

```shl
names := ["Charlie", "Alice", "Bob"];

array::sort(ref names);

println(str::join(names, ", "));
```

Native functions avoid the overhead of starting external processes and preserve the types of the values being processed.

External processes are useful when existing command-line tools provide functionality that is not available directly within shl.

Combining native language features with existing Unix utilities allows scripts to remain concise without requiring every operation to be implemented within the language itself.
