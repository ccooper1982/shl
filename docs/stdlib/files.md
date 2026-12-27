# File Functions

The `file::` and `dir::` namespaces provide functions for creating files and directories, writing file contents and appending to existing files.

For inspecting, listing and removing filesystem entries, see [Path Functions](paths.md).

## Function overview

| Function | Description |
| --- | --- |
| [`file::create()`](#filecreate) | Creates a file, including any missing parent directories. |
| [`dir::create()`](#dircreate) | Creates a directory, including any missing parent directories. |
| [`file::write()`](#filewrite) | Writes contents to a file, replacing any existing contents. |
| [`file::append()`](#fileappend) | Appends contents to a file. |

## Path handling

All file and directory creation functions accept relative and absolute paths.

Relative paths are interpreted relative to the current working directory of the shl process.

Home directory expansion using `~` and `~/` is supported.

See [Path Functions](paths.md) for further information about path handling.

## Error handling

All functions on this page return a boolean indicating whether the operation was successful.

Recoverable operating system errors are reported through `error_code()` and `error_message()`.

Check the return value before assuming that an operation has completed successfully.

```shl
if (!file::create("output/report.txt")) {
    println("Unable to create file: ", error_message());
    exit(1);
}
```

A successful operation clears the current error code.

See [Error Handling](../language/errors.md) for further information.

## Creating files and directories

### file::create()

```text
file::create(path: str) -> bool
```

Creates a file, including any missing parent directories.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The path of the file to create. |

**Return value**

Returns `true` if any required parent directories were successfully created and the file was successfully opened and closed. Otherwise, returns `false`.

**Behaviour**

- Creates an empty file if the file does not exist.
- Creates any missing parent directories.
- Does not truncate or replace the contents of an existing file.
- An existing file is considered a successful result if it can be opened for appending.

**Error behaviour**

If parent directory creation, opening the file or closing the file fails, the function returns `false` and reports the operating system error.

Parent directories created before a subsequent failure are not removed.

**Examples**

Creating an empty file:

```shl
assert(file::create("report.txt"), error_message());
```

Creating a file within a nested directory structure:

```shl
assert(file::create("output/reports/report.txt"), error_message());

assert(path::is_file("output/reports/report.txt"));
assert(path::is_dir("output/reports"));
```

Creating a file within the home directory:

```shl
assert(file::create("~/shl-example/report.txt"), error_message());
```

Preserving existing file contents:

```shl
filename := "shl-example.txt";

assert(file::write(filename, "Existing contents\n"), error_message());
assert(file::create(filename), error_message());
```

The existing contents remain unchanged after calling `file::create()`.

!!! note
    Unlike `file::write()`, this function automatically creates missing parent directories.

### dir::create()

```text
dir::create(path: str) -> bool
```

Creates a directory, including any missing parent directories.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The directory path to create. |

**Return value**

Returns `true` if the directory was successfully created or already exists as a directory.

Returns `false` if an operating system error occurs.

**Behaviour**

- Creates the specified directory.
- Creates any missing parent directories.
- Does not modify the contents of an existing directory.
- Calling this function repeatedly with the same directory is permitted.

**Error behaviour**

If directory creation fails, the function returns `false` and sets the current error code.

For example, creation may fail if a regular file already exists at the specified path or if the process does not have sufficient permissions.

Directories created before a subsequent failure are not removed.

**Examples**

Creating a directory:

```shl
assert(dir::create("output"), error_message());
```

Creating nested directories:

```shl
assert(dir::create("output/reports/daily"), error_message());

assert(path::is_dir("output/reports/daily"));
```

Creating a directory within the home directory:

```shl
assert(dir::create("~/shl-example/output"), error_message());
```

Repeated directory creation:

```shl
assert(dir::create("output"), error_message());
assert(dir::create("output"), error_message());
```

Both calls succeed, provided no operating system error occurs.

## Writing file contents

File writing functions accept a string containing the contents to write.

Contents are written without adding any separators or newline characters. Include newline characters explicitly when required.

Neither `file::write()` nor `file::append()` creates missing parent directories.

Use `dir::create()` or `file::create()` beforehand when the required directory structure may not exist.

### file::write()

```text
file::write(path: str, contents: str) -> bool
```

Writes contents to a file, replacing any existing contents.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The destination file path. |
| `contents` | The string to write to the file. |

**Return value**

Returns `true` if the file was successfully opened, written and closed.

Returns `false` if an error occurs.

**Behaviour**

- Creates the file if it does not exist.
- Truncates an existing file before writing.
- Does not create missing parent directories.
- Does not automatically append a newline.
- Writing an empty string produces an empty file.

**Error behaviour**

Errors encountered when opening, writing or closing the file are reported through `error_code()` and `error_message()`.

If writing fails, the original file contents may already have been removed and the file may contain partially written data.

!!! warning "Replacing existing contents"
    This function replaces the entire contents of an existing file.

    Use `file::append()` to preserve existing contents when adding new data.

**Examples**

Writing a string to a file:

```shl
assert(file::write("message.txt", "Hello, shl!\n"), error_message());
```

Writing multiple lines:

```shl
contents := "First line\nSecond line\nThird line\n";

assert(file::write("output.txt", contents), error_message());
```

Writing an array of strings as individual lines:

```shl
lines := ["Alice", "Bob", "Charlie"];
contents := str::join(lines, "\n") + "\n";

assert(file::write("names.txt", contents), error_message());
```

Writing to a nested directory:

```shl
assert(dir::create("output/reports"), error_message());

assert(
    file::write("output/reports/report.txt", "Report contents\n"),
    error_message()
);
```

Clearing an existing file:

```shl
assert(file::write("output.txt", ""), error_message());
```

### file::append()

```text
file::append(path: str, contents: str) -> bool
```

Appends contents to the end of a file without replacing its existing contents.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The destination file path. |
| `contents` | The string to append to the file. |

**Return value**

Returns `true` if the file was successfully opened, written and closed.

Returns `false` if an error occurs.

**Behaviour**

- Creates the file if it does not exist.
- Preserves existing file contents.
- Writes new contents at the end of the file.
- Does not create missing parent directories.
- Does not automatically append a newline.
- Appending an empty string adds no contents.

**Error behaviour**

Errors encountered when opening, writing or closing the file are reported through `error_code()` and `error_message()`.

If an error occurs while writing, some of the supplied contents may already have been appended.

**Examples**

Appending a line to a log file:

```shl
assert(file::append("activity.log", "Script started\n"), error_message());
```

Appending multiple entries:

```shl
assert(file::append("activity.log", "Processing files\n"), error_message());
assert(file::append("activity.log", "Processing complete\n"), error_message());
```

Combining file writing and appending:

```shl
filename := "report.txt";

assert(file::write(filename, "Report\n"), error_message());
assert(file::append(filename, "------\n"), error_message());
assert(file::append(filename, "Processing complete\n"), error_message());
```

The resulting file contains:

```text
Report
------
Processing complete
```

Appending formatted data:

```shl
name := "Alice";
score := 42;

entry := fmt("{}: {}\n", name, score);

assert(file::append("scores.txt", entry), error_message());
```

## Comparing file operations

| Behaviour | `file::create()` | `file::write()` | `file::append()` |
| --- | --- | --- | --- |
| Creates missing files | Yes | Yes | Yes |
| Creates missing parent directories | Yes | No | No |
| Preserves existing contents | Yes | No | Yes |
| Writes supplied contents | No | Yes | Yes |
| Automatically adds a newline | No | No | No |

## Practical examples

### Generating a directory listing report

The following script lists the immediate contents of a directory, sorts the entries and writes them to a report file.

```shl
#!/usr/bin/env shl

assert(arg_count() == 1, "Expected a directory");

directory := arg_str(0);
entries := path::list(directory);

assert(error_code() == 0, error_message());

array::sort(ref entries);

report := fmt("Directory: {}\n", directory);
report += fmt("Entries: {}\n\n", array::size(entries));

for (entry in entries) {
    report += entry + "\n";
}

assert(dir::create("output"), error_message());
assert(file::write("output/report.txt", report), error_message());

println("Report written to output/report.txt");
```

### Maintaining an activity log

A user-defined function can provide a convenient interface for appending messages to a log file.

```shl
#!/usr/bin/env shl

fn log(message: str)
{
    assert(
        file::append("logs/activity.log", message + "\n"),
        error_message()
    );
}

assert(dir::create("logs"), error_message());

log("Script started");

files := path::list_ext(".", ".txt");

assert(error_code() == 0, error_message());

for (file in files) {
    log("Found file: " + file);
}

log("Script completed");
```

Each invocation of the script appends new entries without replacing previous log contents.

### Capturing external command output

The following example captures the output of an external command and writes it to a file.

```shl
#!/usr/bin/env shl

result := exec(proc("uname", "-a"));

assert(exec::success(result), "Unable to obtain system information");

assert(dir::create("output"), error_message());

assert(
    file::write("output/system.txt", exec::stdout(result)),
    error_message()
);

println("System information saved.");
```

This example requires the external `uname` command to be available.

## Further reading

- [Path Functions](paths.md)
- [String Functions](strings.md)
- [Execution Functions](exec.md)
- [Error Handling](../language/errors.md)
- [Filesystem Automation](../examples/filesystem.md)
