# Filesystem automation

shl provides functions for inspecting paths, listing directories, creating files and directories, and removing filesystem entries.

These functions can be combined with arrays, loops and external processes to automate common filesystem tasks.

## Inspecting paths

Path components can be extracted without accessing the filesystem.

```shl
file := "/home/alice/projects/main.cpp";

println("Filename:  ", path::filename(file));
println("Parent:    ", path::parent(file));
println("Extension: ", path::extension(file));
println("Stem:      ", path::stem(file));
```

Output:

```text
Filename:  main.cpp
Parent:    /home/alice/projects
Extension: .cpp
Stem:      main
```

The path does not need to exist.

## Checking whether a path exists

Before performing a filesystem operation, it can be useful to check whether the target exists.

```shl
directory := home() + "/Documents";

if (path::is_dir(directory)) {
    println("Directory exists: ", directory);
}
else {
    println("Directory not found: ", directory);
}
```

Use `path::is_file()` when a regular file is required:

```shl
file := "README.md";

if (path::is_file(file)) {
    println("Found ", file);
}
```

Unlike `path::exists()`, these functions also check the type of the filesystem entry.

## Listing directory contents

Use `path::list()` to retrieve the immediate contents of a directory.

```shl
directory := home();
entries := path::list(directory);

if (error_code() != 0) {
    println("Unable to list directory: ", error_message());
    exit(1);
}

array::sort(ref entries);

for (entry in entries) {
    println(entry);
}
```

Directory entries are returned in an unspecified order. Sorting the resulting array provides a consistent ordering.

## Listing files by extension

Use `path::list_ext()` to retrieve files with a particular extension.

```shl
files := path::list_ext(".", ".cpp");

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

array::sort(ref files);

println("Found ", array::size(files), " C++ source files");

for (file in files) {
    println("  ", file);
}
```

The extension includes the leading dot and is case-sensitive.

To retrieve absolute paths, supply `true` as the final argument:

```shl
files := path::list_ext(".", ".cpp", true);

for (file in files) {
    println(file);
}
```

## Separating files and directories

Directory contents can be separated into individual collections of files and directories.

```shl
entries := path::list(".", true);

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

files: str[];
directories: str[];

for (entry in entries) {
    if (path::is_file(entry)) {
        array::append(ref files, entry);
    }
    else if (path::is_dir(entry)) {
        array::append(ref directories, entry);
    }
}

array::sort(ref files);
array::sort(ref directories);

println("Directories:");

for (directory in directories) {
    println("  ", path::filename(directory));
}

println("Files:");

for (file in files) {
    println("  ", path::filename(file));
}

```

Absolute paths are used so that each filesystem entry can be inspected directly.

## Creating a directory structure

Use `dir::create()` to create directories, including any missing parent directories.

```shl
root := home() + "/shl-example";

directories := [
    root + "/src",
    root + "/build",
    root + "/logs"
];

for (directory in directories) {
    if (!dir::create(directory)) {
        println("Unable to create ", directory);
        println(error_message());
        exit(1);
    }

    println("Directory ready: ", directory);
}
```

The resulting directory structure is:

```text
shl-example/
    src/
    build/
    logs/
```

Running the script again is safe because creating a directory that already exists is considered successful.

## Creating files

Use `file::create()` to create an empty file without overwriting existing contents.

```shl
file := home() + "/shl-example/logs/application.log";

if (!file::create(file)) {
    println("Unable to create file: ", error_message());
    exit(1);
}

println("File ready: ", file);
```

Any missing parent directories are created automatically.

## Writing a report

Construct a string containing directory information and write it to a file.

```shl
directory := home();
entries := path::list(directory);

if (error_code() != 0) {
    println(error_message());
    exit(1);
}

array::sort(ref entries);

report := "Directory report\n";
report += "Directory: " + directory + "\n";
report += fmt("Entries: {}\n\n", array::size(entries));

for (entry in entries) {
    report += entry + "\n";
}

destination := home() + "/shl-directory-report.txt";

if (!file::write(destination, report)) {
    println("Unable to write report: ", error_message());
    exit(1);
}

println("Report written to ", destination);
```

`file::write()` replaces any existing contents of the destination file.

## Appending to a log file

Use `file::append()` to add information to a file without replacing its existing contents.

```shl
fn log_message(file: str, message: str) {
    if (!file::append(file, message + "\n")) {
        println("Logging failed: ", error_message());
        exit(1);
    }
}

log_file := home() + "/shl-example.log";

log_message(log_file, "Starting task");
log_message(log_file, "Processing files");
log_message(log_file, "Task completed");
```

Each call appends a new line to the log file.

Running the script multiple times adds further entries to the same file.

## Removing generated files

Use `path::rmv()` to remove files that are no longer required.

```shl
file := home() + "/shl-directory-report.txt";

if (path::is_file(file)) {
    if (!path::rmv(file)) {
        println("Unable to remove file: ", error_message());
        exit(1);
    }

    println("Removed ", file);
}
```

An entire directory and its contents can be removed using `path::rmv_dir()`.

```shl
directory := home() + "/shl-example";

if (path::is_dir(directory)) {
    answer := prompt("Remove " + directory + "? [y/N]: ");

    if (answer == "y") {
        if (!path::rmv_dir(directory)) {
            println("Removal failed: ", error_message());
            exit(1);
        }

        println("Directory removed");
    }
}
```

!!! warning "Recursive removal"
    `path::rmv_dir()` removes the directory and all its contents. Always verify the target path before performing recursive removal.

## Recursively finding files

The directory listing functions operate on a single directory. Recursion can be used to search an entire directory tree.

The following function collects files matching a specified extension:

```shl
fn find_files(directory: str, extension: str, files: ref str[]) {
    entries := path::list(directory, true);

    if (error_code() != 0) {
        println("Unable to list ", directory, ": ", error_message());
        return;
    }

    for (entry in entries) {
        if (path::is_dir(entry)) {
            find_files(entry, extension, ref files);
        }
        else if (path::is_file(entry) && path::extension(entry) == extension) {
            array::append(ref files, entry);
        }
    }
}

files: str[];

find_files(".", ".cpp", ref files);

array::sort(ref files);

println("Found ", array::size(files), " C++ source files:");

for (file in files) {
    println(file);
}
```

The result array is passed by reference so that each recursive call appends to the same collection.

If a directory cannot be listed, the function reports the error and continues searching other directories. The resulting collection may therefore be incomplete.

!!! warning "Symbolic links"
    `path::is_dir()` follows symbolic links. Recursive traversal may encounter directory cycles through symbolic links. This example is intended for directory trees without such cycles.

## Checking project requirements

Filesystem checks can be combined with array operations to verify that a project contains the required files.

```shl
required := [
    "meson.build",
    "README.md",
    "LICENSE"
];

missing: str[];

for (file in required) {
    if (!path::is_file(file)) {
        array::append(ref missing, file);
    }
}

if (!array::is_empty(missing)) {
    println("Missing project files:");

    for (file in missing) {
        println("  ", file);
    }

    exit(1);
}

println("All required project files are present");
```

This pattern is useful for validating project structures before running build tools, generating reports or performing other automated tasks.

## Combining filesystem operations with external processes

Filesystem operations can be combined with external commands when additional functionality is required.

The following example counts the lines in each C++ source file in the current directory:

```shl
files := path::list_ext(".", ".cpp", true);

if (error_code() != 0)
{
    println(error_message());
    exit(1);
}

array::sort(ref files);

for (file in files)
{
    # Supply the filename directly as a process argument.
    result := exec(proc("wc", "-l", "--", file), true);

    if (error_code() != 0) {
        println("Execution failed: ", error_message());
        exit(1);
    }

    if (!exec::success(result)) {
        println("Unable to count lines in ", file);
        exit(1);
    }

    println(exec::stdout(result));
}
```

This example requires the external `wc` executable.

Each filename is passed as a separate process argument, so filenames containing spaces do not require additional shell quoting.

The next page explores external processes and pipelines in more detail.
