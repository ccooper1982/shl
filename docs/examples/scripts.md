# Practical scripts

This page demonstrates complete scripts that combine shl's language features, standard library and external processes to automate everyday tasks.

Each example can be saved as a `.shl` file and executed using the shl interpreter.

Alternatively, the scripts can be made executable using `chmod +x` and executed directly using the shebang at the beginning of each script.

## Checking development tools

**File:** `check-tools.shl`

This script checks whether the executables required by a development environment are available.

```shl
#!/usr/bin/env shl

required := [
    "git",
    "clang",
    "clang++",
    "meson",
    "ninja",
    "tree-sitter"
];

missing: str[];

println("Checking development tools...\n");

for (tool in required) {
    if (proc::exists(tool)) {
        println("[OK]      ", tool);
    }
    else {
        println("[MISSING] ", tool);
        array::append(ref missing, tool);
    }
}

println();

if (!array::is_empty(missing)) {
    println("Missing tools: ", str::join(missing, ", "));
    exit(1);
}

println("All required tools are available");
```

Run the script:

```bash
shl check-tools.shl
```

Example output:

```text
Checking development tools...

[OK]      git
[OK]      clang
[OK]      clang++
[OK]      meson
[OK]      ninja
[MISSING] tree-sitter

Missing tools: tree-sitter
```

The script returns a non-zero exit code if any required executable is missing, making it suitable for use as a prerequisite check in a larger automation workflow.

## Finding files recursively

**File:** `find-files.shl`

This script searches a directory tree for files matching a specified extension.

The directory and extension are supplied as command-line arguments.

```shl
#!/usr/bin/env shl

fn find_files(directory: str, extension: str, files: ref str[]) {
    entries := path::list(directory, true);

    if (error_code() != 0) {
        println("Unable to list ", directory, ": ", error_message());
        exit(1);
    }

    for (entry in entries) {
        if (path::is_dir(entry)) {
            find_files(entry, extension, ref files);
        }
        else {
            if (path::is_file(entry) &&
                path::extension(entry) == extension) {
                array::append(ref files, entry);
            }
        }
    }
}

if (arg_count() != 2) {
    println("Usage: find-files.shl <directory> <extension>");
    exit(1);
}

directory := arg_str(0);
extension := arg_str(1);

if (!path::is_dir(directory)) {
    println("Invalid directory: ", directory);
    exit(1);
}

files: str[];

find_files(directory, extension, ref files);
array::sort(ref files);

for (file in files) {
    println(file);
}

println("\nFound ", array::size(files), " matching files");
```

Find all C++ source files within a project:

```bash
shl find-files.shl ~/projects/example .cpp
```

Example output:

```text
/home/alice/projects/example/src/main.cpp
/home/alice/projects/example/src/parser.cpp
/home/alice/projects/example/tests/parser_tests.cpp

Found 3 matching files
```

The recursive function appends matching files to a shared array using a reference parameter.

The resulting array is sorted before being displayed.

!!! warning "Symbolic links"
    Directory checks follow symbolic links. This script is intended for directory trees without symbolic link cycles.

## Generating a source code report

**File:** `source-report.shl`

This script generates a report containing the line count of each C++ source file in a directory, along with the total number of files and lines.

It demonstrates filesystem inspection, external command execution, numeric conversion and report generation.

```shl
#!/usr/bin/env shl

fn count_lines(file: str) -> int {
    result := exec(proc("wc", "-l"), false);

    result = exec(proc("wc", "-l", "--", file));

    if (error_code() != 0) {
        println("Unable to execute wc: ", error_message());
        exit(1);
    }

    if (!exec::success(result)) {
        println("Unable to count lines in ", file);
        exit(1);
    }

    output := str::trim(exec::stdout(result));
    parts := str::split(output, " ");

    return to_int(parts[0]);
}

if (arg_count() != 2) {
    println("Usage: source-report.shl <directory> <output-file>");
    exit(1);
}

directory := arg_str(0);
destination := arg_str(1);

if (!path::is_dir(directory)) {
    println("Invalid directory: ", directory);
    exit(1);
}

if (!proc::exists("wc")) {
    println("The wc executable is required");
    exit(1);
}

files := path::list_ext(directory, ".cpp", true);

if (error_code() != 0) {
    println("Unable to list files: ", error_message());
    exit(1);
}

array::sort(ref files);

total := 0;

report := "Source code report\n";
report += "Directory: " + directory + "\n\n";
report += fmt("{:>8}  {}\n", "Lines", "File");
report += "----------------------------------------\n";

for (file in files) {
    lines := count_lines(file);
    total += lines;

    report += fmt("{:>8}  {}\n", lines, path::filename(file));
}

report += "----------------------------------------\n";
report += fmt("Total files: {}\n", array::size(files));
report += fmt("Total lines: {}\n", total);

if (!file::write(destination, report)) {
    println("Unable to write report: ", error_message());
    exit(1);
}

print(report);
println("\nReport written to ", destination);
```

Run the script:

```bash
shl source-report.shl ./src report.txt
```

Example output:

```text
Source code report
Directory: ./src

   Lines  File
----------------------------------------
     120  main.cpp
     340  parser.cpp
      85  utils.cpp
----------------------------------------
Total files: 3
Total lines: 545

Report written to report.txt
```

The script uses the external `wc` executable to count newline characters in each file, while shl handles iteration, accumulation, formatting and file output.

Only files immediately within the supplied directory are included.

Any existing contents of the destination file are replaced.

## Analysing a log file

**File:** `log-report.shl`

This script counts occurrences of common log levels within a text file.

The external `cat` executable reads the file, while shl performs the text processing.

```shl
#!/usr/bin/env shl

if (arg_count() != 1) {
    println("Usage: log-report.shl <log-file>");
    exit(1);
}

file := arg_str(0);

if (!path::is_file(file)) {
    println("Invalid log file: ", file);
    exit(1);
}

result := exec(proc("cat", "--", file));

if (error_code() != 0) {
    println("Unable to execute cat: ", error_message());
    exit(1);
}

if (!exec::success(result)) {
    println("Unable to read log file");
    exit(1);
}

lines := str::split(exec::stdout(result), "\n");

info := 0;
warnings := 0;
errors := 0;
other := 0;
total := 0;

for (line in lines)
{
    if (!str::is_empty(str::trim(line)))
    {
        total += 1;

        if (str::starts_with(line, "[INFO]")) {
            info += 1;
        }
        else if (str::starts_with(line, "[WARN]")) {
            warnings += 1;
        }
        else if (str::starts_with(line, "[ERROR]")) {
            errors += 1;
        }
        else {
            other += 1;
        }
    }
}

println("Log report: ", file);
println("------------------------------");
println("Information: ", info);
println("Warnings:    ", warnings);
println("Errors:      ", errors);
println("Other:       ", other);
println("------------------------------");
println("Total:       ", total);

if (errors > 0) {
    println("\nErrors were detected");
    exit(1);
}
```

Given a file named `application.log` containing:

```text
[INFO] Application started
[INFO] Configuration loaded
[WARN] Connection delayed
[ERROR] Connection failed
[INFO] Application stopped
```

Run the script:

```bash
shl log-report.shl application.log
```

Output:

```text
Log report: application.log
------------------------------
Information: 3
Warnings:    1
Errors:      1
Other:       0
------------------------------
Total:       5

Errors were detected
```

The script returns a non-zero exit code when errors are detected.

This example expects log levels to appear at the beginning of each line. Empty and whitespace-only lines are ignored.

The entire log file is captured in memory, so this approach is intended for reasonably sized files.

## Automating a Meson build

**File:** `build.shl`

This script automates configuring, compiling and testing a Meson project.

It demonstrates reusable functions, process values, command-line arguments and error handling.

```shl
#!/usr/bin/env shl

fn run_command(description: str, command: process) {
    println("\n== ", description, " ==");

    result := exec(command);

    if (error_code() != 0) {
        println("Execution failed: ", error_message());
        exit(1);
    }

    print(exec::stdout(result));

    if (!exec::success(result)) {
        println("Command failed with exit code ",
                exec::exit_code(result));

        exit(1);
    }
}

if (arg_count() > 1) {
    println("Usage: build.shl [debug|release]");
    exit(1);
}

build_type := "release";

if (arg_count() == 1) {
    build_type = arg_str(0);
}

if (!array::contains(["debug", "release"], build_type)) {
    println("Invalid build type: ", build_type);
    exit(1);
}

if (!path::is_file("meson.build")) {
    println("Run this script from the project root");
    exit(1);
}

for (tool in ["meson", "ninja"]) {
    if (!proc::exists(tool)) {
        println("Required executable not found: ", tool);
        exit(1);
    }
}

build_directory := "build-" + build_type;

if (!path::is_dir(build_directory)) {
    run_command(
        "Configuring project",
        proc("meson", "setup", build_directory,
             "--buildtype=" + build_type)
    );
}
else {
    run_command(
        "Reconfiguring project",
        proc("meson", "setup", "--reconfigure",
             build_directory, "--buildtype=" + build_type)
    );
}

run_command(
    "Compiling project",
    proc("meson", "compile", "-C", build_directory)
);

run_command(
    "Running tests",
    proc("meson", "test", "-C", build_directory,
         "--print-errorlogs")
);

println("\nBuild and tests completed successfully");
```

Build and test a release configuration:

```bash
shl build.shl
```

Build and test a debug configuration:

```bash
shl build.shl debug
```

Separate build directories are maintained for each configuration:

```text
project/
    meson.build
    build.shl
    build-debug/
    build-release/
```

If configuration, compilation or testing fails, the script terminates without executing subsequent commands.

The `run_command()` function centralises execution and error handling, allowing the main script to concentrate on the build workflow.

Standard output is captured and displayed after each command completes. Standard error is inherited and may be displayed while the command is running.

## Putting it all together

These examples demonstrate several common patterns when writing shl scripts:

- Use command-line arguments to make scripts reusable.
- Validate inputs before performing operations.
- Check operating system errors separately from process exit codes.
- Encapsulate repeated operations in functions.
- Use arrays to collect and organise values.
- Use reference parameters when functions need to modify existing collections.
- Use native standard library functions where appropriate.
- Delegate specialised operations to existing external executables.

shl is designed to complement existing command-line tools rather than replace them.

By combining structured programming with native filesystem operations and composable processes, shl allows everyday automation tasks to be expressed without relying on shell command strings, implicit word splitting or complex quoting rules.
