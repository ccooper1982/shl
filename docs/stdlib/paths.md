# Path Functions

The `path::` namespace provides functions for inspecting filesystem paths, extracting path components, listing directory contents and removing filesystem entries.

Path functions fall into two categories:

- **Filesystem operations** interact with the filesystem and may report operating system errors.
- **Lexical operations** inspect the structure of a path without accessing the filesystem.

Paths are represented using the `str` type.

## Path handling

### Relative and absolute paths

Filesystem operations accept both relative and absolute paths.

Relative paths are interpreted relative to the current working directory of the shl process.

```shl
path::exists("README.md");
path::exists("/etc/hosts");
```

### Home directory expansion

Filesystem operations support home directory expansion using `~` and `~/`.

```shl
path::exists("~");
path::exists("~/Documents");
```

The home directory is obtained from the `HOME` environment variable.

If `HOME` is not defined, the supplied path is used unchanged.

Expansion of another user's home directory using `~username` is not supported.

Lexical operations do not perform home directory expansion.

```shl
assert(path::parent("~/Documents") == "~");
```

### Error handling

Filesystem operations report recoverable operating system errors through `error_code()` and `error_message()`.

A zero error code indicates that no operating system error was reported.

A function returning `false` or an empty array does not necessarily indicate an error. For example, a path may not exist, or a directory may contain no entries.

Check the error code immediately after the relevant filesystem operation.

Lexical operations do not modify the current error code.

See [Error Handling](../language/errors.md) for further information.

## Function overview

| Function | Description |
| --- | --- |
| [`path::exists()`](#pathexists) | Determines whether a path exists. |
| [`path::is_file()`](#pathis_file) | Determines whether a path identifies a regular file. |
| [`path::is_dir()`](#pathis_dir) | Determines whether a path identifies a directory. |
| [`path::filename()`](#pathfilename) | Extracts the filename component of a path. |
| [`path::parent()`](#pathparent) | Extracts the parent path. |
| [`path::extension()`](#pathextension) | Extracts the filename extension. |
| [`path::stem()`](#pathstem) | Extracts the filename without its final extension. |
| [`path::list()`](#pathlist) | Lists the immediate contents of a directory. |
| [`path::list_ext()`](#pathlist_ext) | Lists regular files with a specified extension. |
| [`path::rmv()`](#pathrmv) | Removes a filesystem entry. |
| [`path::rmv_dir()`](#pathrmv_dir) | Recursively removes a directory and its contents. |

## Inspecting the filesystem

### path::exists()

```text
path::exists(path: str) -> bool
```

Determines whether a filesystem path exists.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The filesystem path to inspect. |

**Return value**

Returns `true` if the path exists. Otherwise, returns `false`.

This function is not restricted to regular files and directories.

Symbolic links are followed when determining whether a path exists. A symbolic link whose target does not exist returns `false`.

**Error behaviour**

If an operating system error occurs, the function returns `false` and sets the current error code.

A nonexistent path is not itself considered an error.

**Examples**

Checking whether a path exists:

```shl
if (path::exists("/etc/hosts")) {
    println("Hosts file exists.");
}
```

Checking for a configuration file:

```shl
config := "~/config.txt";

if (path::exists(config)) {
    println("Configuration exists.");
} else {
    println("Configuration not found.");
}
```

Distinguishing a missing path from an operating system error:

```shl
target := "~/Documents";
exists := path::exists(target);

if (error_code() != 0) {
    println("Unable to inspect path: ", error_message());
    exit(1);
}

if (exists) {
    println("Path exists.");
} else {
    println("Path does not exist.");
}
```

### path::is_file()

```text
path::is_file(path: str) -> bool
```

Determines whether a path identifies a regular file.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The filesystem path to inspect. |

**Return value**

Returns `true` if the path identifies a regular file. Otherwise, returns `false`.

Directories, sockets, named pipes and other non-regular filesystem entries return `false`.

Symbolic links are followed. A symbolic link referring to a regular file returns `true`.

**Error behaviour**

Operating system errors are reported through `error_code()` and `error_message()`.

A nonexistent path returns `false` without reporting a missing-file error.

**Examples**

```shl
if (path::is_file("/etc/hosts")) {
    println("Path identifies a regular file.");
}
```

Validating a script argument:

```shl
assert(arg_count() == 1, "Expected a filename");

filename := arg_str(0);

if (!path::is_file(filename)) {
    if (error_code() != 0) {
        println("Unable to inspect file: ", error_message());
    } else {
        println("Not a regular file: ", filename);
    }

    exit(1);
}

println("File: ", filename);
```

### path::is_dir()

```text
path::is_dir(path: str) -> bool
```

Determines whether a path identifies a directory.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The filesystem path to inspect. |

**Return value**

Returns `true` if the path identifies a directory. Otherwise, returns `false`.

Symbolic links are followed. A symbolic link referring to a directory returns `true`.

**Error behaviour**

Operating system errors are reported through `error_code()` and `error_message()`.

A nonexistent path returns `false` without reporting a missing-file error.

**Examples**

```shl
assert(path::is_dir("."));
```

Checking whether a directory exists:

```shl
directory := "~/Documents";

if (path::is_dir(directory)) {
    println("Directory exists.");
}
```

Distinguishing regular files from directories:

```shl
target := "/etc";

if (path::is_dir(target)) {
    println("Directory: ", target);
} else {
    if (path::is_file(target)) {
        println("Regular file: ", target);
    }
}
```

## Path components

The following functions perform lexical path operations.

They do not require the supplied path to exist and do not resolve symbolic links, expand home directory references or convert relative paths into absolute paths.

### path::filename()

```text
path::filename(path: str) -> str
```

Extracts the final filename component of a path.

Despite its name, this function can also extract the final component of a directory path.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The path to inspect. |

**Return value**

The final component of the supplied path.

If the path does not contain a filename component, an empty string is returned.

A trailing directory separator results in an empty filename component.

**Examples**

```shl
assert(path::filename("/home/alice/report.txt") == "report.txt");
assert(path::filename("src/main.cpp") == "main.cpp");
assert(path::filename("README.md") == "README.md");
assert(path::filename("/home/alice") == "alice");
```

Paths ending with a directory separator:

```shl
assert(path::filename("/home/alice/") == "");
assert(path::filename("/") == "");
assert(path::filename("") == "");
```

The supplied path does not need to exist.

```shl
assert(path::filename("/nonexistent/example.txt") == "example.txt");
```

### path::parent()

```text
path::parent(path: str) -> str
```

Extracts the parent component of a path.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The path to inspect. |

**Return value**

The parent path of the supplied path.

If the path does not have a parent component, an empty string is returned.

The parent of the filesystem root is the root itself.

**Examples**

```shl
assert(path::parent("/home/alice/report.txt") == "/home/alice");
assert(path::parent("src/main.cpp") == "src");
assert(path::parent("README.md") == "");
assert(path::parent("/") == "/");
```

Relative path components are preserved:

```shl
assert(path::parent("../src/main.cpp") == "../src");
assert(path::parent("src/../main.cpp") == "src/..");
```

Trailing directory separators affect the resulting parent path:

```shl
assert(path::parent("/home/alice/") == "/home/alice");
```

Home directory references are not expanded:

```shl
assert(path::parent("~/report.txt") == "~");
```

### path::extension()

```text
path::extension(path: str) -> str
```

Extracts the final extension of the filename component of a path.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The path to inspect. |

**Return value**

The final filename extension, including its leading dot.

If the filename does not have an extension, an empty string is returned.

A leading dot in a filename does not, by itself, identify an extension.

**Examples**

```shl
assert(path::extension("main.cpp") == ".cpp");
assert(path::extension("/home/alice/report.txt") == ".txt");
assert(path::extension("README") == "");
```

Only the final extension is returned:

```shl
assert(path::extension("archive.tar.gz") == ".gz");
```

Hidden filenames:

```shl
assert(path::extension(".gitignore") == "");
assert(path::extension(".config.json") == ".json");
```

Additional edge cases:

```shl
assert(path::extension("filename.") == ".");
assert(path::extension(".") == "");
assert(path::extension("..") == "");
assert(path::extension("") == "");
```

!!! note
    To match a compound extension such as `.tar.gz`, use `str::ends_with()`.

    ```shl
    assert(str::ends_with("archive.tar.gz", ".tar.gz"));
    ```

### path::stem()

```text
path::stem(path: str) -> str
```

Extracts the filename component of a path without its final extension.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The path to inspect. |

**Return value**

The filename without its final extension.

If the filename has no extension, the complete filename is returned.

If the path has no filename component, an empty string is returned.

**Examples**

```shl
assert(path::stem("main.cpp") == "main");
assert(path::stem("/home/alice/report.txt") == "report");
assert(path::stem("README") == "README");
```

Only the final extension is removed:

```shl
assert(path::stem("archive.tar.gz") == "archive.tar");
```

Hidden filenames:

```shl
assert(path::stem(".gitignore") == ".gitignore");
assert(path::stem(".config.json") == ".config");
```

Additional edge cases:

```shl
assert(path::stem("filename.") == "filename");
assert(path::stem("/home/alice/") == "");
assert(path::stem("") == "");
```

Constructing a filename with a different extension:

```shl
source := "main.cpp";
object := path::stem(source) + ".o";

assert(object == "main.o");
```

## Listing directory contents

Directory listing functions return arrays of strings.

Both listing functions inspect only the immediate contents of the specified directory. They do not recursively traverse subdirectories.

The order of returned entries is unspecified. Use `array::sort()` when a predictable ordering is required.

Hidden entries are included. The special directory entries `.` and `..` are not included.

### path::list()

```text
path::list(path: str, full_path: bool = false) -> str[]
```

Lists the immediate contents of a directory.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The directory to inspect. |
| `full_path` | When `true`, returns absolute paths. When `false`, returns only entry names. Defaults to `false`. |

**Return value**

An array containing the directory entries.

Regular files, directories, symbolic links and other filesystem entries are included.

An empty directory produces an empty array.

When `full_path` is `true`, returned paths are absolute but are not necessarily canonical. Symbolic links and relative path components are not resolved as part of constructing the returned paths.

**Error behaviour**

If an operating system error occurs while listing the directory, an empty array is returned and the current error code is set.

An empty array therefore does not necessarily indicate that the directory is empty.

**Examples**

Listing the current directory:

```shl
entries := path::list(".");

for (entry in entries) {
    println(entry);
}
```

Listing entries using absolute paths:

```shl
entries := path::list(".", true);

for (entry in entries) {
    println(entry);
}
```

Listing a directory in alphabetical order:

```shl
entries := path::list(".");

assert(error_code() == 0, error_message());

array::sort(ref entries);

for (entry in entries) {
    println(entry);
}
```

Handling filesystem errors:

```shl
entries := path::list("~/Documents");

if (error_code() != 0) {
    println("Unable to list directory: ", error_message());
    exit(1);
}

println("Found ", array::size(entries), " entries.");
```

Listing only directories:

```shl
entries := path::list(".", true);

assert(error_code() == 0, error_message());

for (entry in entries) {
    if (path::is_dir(entry)) {
        println(entry);
    }
}
```

!!! tip
    Use `full_path = true` when returned entries will be passed to other filesystem functions.

    Entry names returned by default are relative to the directory being listed, which may differ from the current working directory.

### path::list_ext()

```text
path::list_ext(path: str, extension: str, full_path: bool = false) -> str[]
```

Lists regular files within a directory whose final filename extension matches the supplied extension.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The directory to inspect. |
| `extension` | The filename extension to match, including its leading dot. |
| `full_path` | When `true`, returns absolute paths. When `false`, returns only filenames. Defaults to `false`. |

**Return value**

An array containing the matching filenames or absolute paths.

Only regular files are included. Symbolic links referring to regular files may also be included.

Extension matching is case-sensitive.

An empty array is returned if no matching files are found.

**Behaviour**

- Subdirectories are not traversed.
- Directories are not included, even if their names have the specified extension.
- Hidden files are included if their extensions match.
- Only the final filename extension is compared.
- An empty extension matches regular files that have no extension.

**Error behaviour**

Operating system errors are reported through `error_code()` and `error_message()`.

Check the current error code to distinguish an empty result from a failed directory listing.

**Examples**

Listing C++ source files:

```shl
files := path::list_ext(".", ".cpp");

assert(error_code() == 0, error_message());

for (file in files) {
    println(file);
}
```

Listing Markdown files using absolute paths:

```shl
files := path::list_ext(".", ".md", true);

assert(error_code() == 0, error_message());

for (file in files) {
    println(file);
}
```

Listing files without an extension:

```shl
files := path::list_ext(".", "");

assert(error_code() == 0, error_message());

for (file in files) {
    println(file);
}
```

Listing files with compound extensions:

```shl
files := path::list_ext(".", ".gz", true);

assert(error_code() == 0, error_message());

for (file in files) {
    if (str::ends_with(file, ".tar.gz")) {
        println(file);
    }
}
```

!!! important "Extension matching"
    Include the leading dot when specifying an extension.

    ```shl
    path::list_ext(".", ".cpp");
    ```

    The extension `"cpp"` does not match files whose extension is `".cpp"`.

    Similarly, `".tar.gz"` does not match the final extension of `"archive.tar.gz"`, which is `".gz"`.

## Removing filesystem entries

The following functions remove filesystem entries directly.

Removed files are not moved to a desktop trash or recycle bin.

### path::rmv()

```text
path::rmv(path: str) -> bool
```

Removes a filesystem entry.

The entry may be a regular file, an empty directory, a symbolic link or another removable filesystem entry.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The filesystem entry to remove. |

**Return value**

Returns `true` if no operating system error occurred. Otherwise, returns `false`.

If the supplied path does not exist, the operation is considered successful.

**Behaviour**

- Regular files are removed.
- Empty directories are removed.
- Symbolic links are removed without removing their targets.
- Non-empty directories are not recursively removed.

**Error behaviour**

If removal fails, the function returns `false` and sets the current error code.

Attempting to remove a non-empty directory results in an operating system error.

**Examples**

Creating and removing a temporary file:

```shl
filename := "./shl-example.tmp";

assert(!path::exists(filename), "Example file already exists");
assert(error_code() == 0, error_message());

assert(file::create(filename), error_message());
assert(path::exists(filename));

assert(path::rmv(filename), error_message());
assert(!path::exists(filename));
```

Removing an empty directory:

```shl
directory := "./shl-example-empty";

assert(!path::exists(directory), "Example directory already exists");
assert(error_code() == 0, error_message());

assert(dir::create(directory), error_message());
assert(path::rmv(directory), error_message());

assert(!path::exists(directory));
```

Removing a path that no longer exists:

```shl
filename := "./shl-example.tmp";

assert(!path::exists(filename));
assert(error_code() == 0, error_message());

assert(path::rmv(filename));
assert(error_code() == 0);
```

!!! note
    A successful return value indicates that no operating system error occurred. It does not indicate whether a filesystem entry actually existed before the operation.

### path::rmv_dir()

```text
path::rmv_dir(path: str) -> bool
```

Recursively removes a directory and its contents.

**Parameters**

| Parameter | Description |
| --- | --- |
| `path` | The filesystem path to remove recursively. |

**Return value**

Returns `true` if no operating system error occurred. Otherwise, returns `false`.

If the supplied path does not exist, the operation is considered successful.

**Behaviour**

- Files and subdirectories contained within the directory are recursively removed.
- The supplied directory itself is removed.
- Symbolic links encountered during removal are removed without recursively traversing their targets.
- If the supplied path identifies a regular file or symbolic link, that entry is removed directly.

**Error behaviour**

If removal fails, the function returns `false` and sets the current error code.

Recursive removal is not an atomic operation. Some entries may already have been removed before an error occurs.

!!! warning "Recursive removal"
    This function permanently removes directory contents.

    Verify the supplied path before calling this function, particularly when the path is obtained from a script argument, environment variable or user input.

**Examples**

Creating and removing a temporary directory structure:

```shl
directory := "./shl-example-tree";

assert(!path::exists(directory), "Example directory already exists");
assert(error_code() == 0, error_message());

assert(dir::create(directory + "/nested"), error_message());
assert(file::create(directory + "/first.txt"), error_message());
assert(file::create(directory + "/nested/second.txt"), error_message());

assert(path::is_dir(directory));

assert(path::rmv_dir(directory), error_message());
assert(!path::exists(directory));
```

## Practical examples

### Inspecting path components

The following script displays the individual components of a path supplied as a script argument.

```shl
#!/usr/bin/env shl

assert(arg_count() == 1, "Expected a path");

target := arg_str(0);

println("Path:      ", target);
println("Parent:    ", path::parent(target));
println("Filename:  ", path::filename(target));
println("Stem:      ", path::stem(target));
println("Extension: ", path::extension(target));
```

Example invocation:

```bash
shl inspect.shl src/main.cpp
```

Output:

```text
Path:      src/main.cpp
Parent:    src
Filename:  main.cpp
Stem:      main
Extension: .cpp
```

### Listing source files

The following script lists C++ source files in a specified directory.

```shl
#!/usr/bin/env shl

assert(arg_count() == 1, "Expected a directory");

directory := arg_str(0);

files := path::list_ext(directory, ".cpp");

if (error_code() != 0) {
    println("Unable to list source files: ", error_message());
    exit(1);
}

array::sort(ref files);

println("Found ", array::size(files), " source files:");

for (file in files) {
    println("  ", file);
}
```

### Recursively listing regular files

The following example demonstrates how directory listing functions can be combined with user-defined functions to recursively traverse a directory structure.

```shl
#!/usr/bin/env shl

fn list_files(directory: str)
{
    entries := path::list(directory, true);

    if (error_code() != 0) {
        println("Unable to list ", directory, ": ", error_message());
        return;
    }

    for (entry in entries) {
        if (path::is_dir(entry)) {
            list_files(entry);
        } else {
            if (path::is_file(entry)) {
                println(entry);
            }
        }
    }
}

assert(arg_count() == 1, "Expected a directory");

list_files(arg_str(0));
```

!!! warning "Symbolic links"
    `path::is_dir()` follows symbolic links. The recursive example above does not detect symbolic link cycles and should only be used with directory structures known not to contain such cycles.

## Further reading

- [File Functions](files.md)
- [String Functions](strings.md)
- [Array Functions](arrays.md)
- [Error Handling](../language/errors.md)
- [Filesystem Automation](../examples/filesystem.md)
