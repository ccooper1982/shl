# Installation

shl is available as a prebuilt Linux executable or can be compiled from source.

Installing a prebuilt binary is the simplest way to get started and does not require a compiler or development environment.

## Installing a prebuilt binary

### System requirements

| Requirement | Description |
|---|---|
| Operating system | Linux |
| Architecture | x86-64 |
| glibc | 2.38 or newer |

Tree-sitter, fmt and the C++ runtime are statically linked into the executable. No additional runtime libraries need to be installed beyond the required glibc version.

To check your system's glibc version, run:

```bash
ldd --version
```

!!! note "Platform support"
    Prebuilt binaries are currently available for Linux x86-64 only. Other platforms, including macOS, have not yet been officially tested.

### Downloading shl

Visit the [GitHub Releases](https://github.com/ccooper1982/shl/releases) page and download the latest release archive and its accompanying `SHA256SUMS` file.

For version 0.1.0, the files are:

- `shl-0.1.0-linux-x86_64.tar.gz`
- `SHA256SUMS`

Alternatively, download them directly from the command line:

```bash
curl -LO https://github.com/ccooper1982/shl/releases/download/v0.1.0/shl-0.1.0-linux-x86_64.tar.gz

curl -LO https://github.com/ccooper1982/shl/releases/download/v0.1.0/SHA256SUMS
```

### Verifying the download

Before extracting the archive, verify its SHA-256 checksum:

```bash
sha256sum -c SHA256SUMS
```

The expected output is:

```text
shl-0.1.0-linux-x86_64.tar.gz: OK
```

!!! warning
    If checksum verification fails, discard the downloaded archive and download it again.

### Extracting the archive

```bash
tar -xzf shl-0.1.0-linux-x86_64.tar.gz
```

The extracted directory contains the shl executable and accompanying documentation and licence files.

You can run the executable directly without installing it:

```bash
./shl-0.1.0-linux-x86_64/shl
```

### Installing for the current user

To install shl without requiring administrator privileges:

```bash
mkdir -p ~/.local/bin

install -m 755 shl-0.1.0-linux-x86_64/shl ~/.local/bin/shl
```

Ensure that `~/.local/bin` is included in your `PATH`.

If necessary, add the following to your shell's startup configuration:

```bash
export PATH="$HOME/.local/bin:$PATH"
```

### Installing system-wide

Alternatively, install shl for all users:

```bash
sudo install -m 755 shl-0.1.0-linux-x86_64/shl /usr/local/bin/shl
```

Once installed, shl can be invoked from any directory.

## Building from source

Building from source allows you to use the latest development version, contribute to the project or build shl for your own environment.

### Build requirements

The following tools are required:

- A C compiler
- A C++ compiler and standard library with sufficient C++23 support
- Meson
- Ninja
- Tree-sitter CLI
- Git

The release build is compiled using GCC 15. Clang can also be used with a sufficiently recent C++ standard library.

Tree-sitter, fmt and GoogleTest can be obtained automatically by Meson through its subproject dependency mechanism.

An internet connection may be required during the initial build configuration to download these dependencies.

!!! important "C++23 support"
    Supporting the `-std=c++23` compiler option does not necessarily mean that all C++23 standard library features are available.

    GCC 15 is the tested GCC toolchain for the release build. Older compiler and standard library combinations may fail to compile shl.

### Installing build dependencies

#### Arch Linux

```bash
sudo pacman -S base-devel git meson ninja tree-sitter-cli
```

To build using Clang, additionally install:

```bash
sudo pacman -S clang
```

#### Other Linux distributions

Install the equivalent packages using your distribution's package manager.

Ensure that your compiler and standard library provide the required C++23 functionality. Long-term support distributions may require a newer toolchain than the one provided by default.

The Tree-sitter CLI can also be installed using npm:

```bash
npm install -g tree-sitter-cli
```

### Obtaining the source code

Clone the repository:

```bash
git clone https://github.com/ccooper1982/shl.git
cd shl
```

To build a specific release, check out its corresponding tag:

```bash
git checkout v0.1.0
```

### Generating the parser

shl uses Tree-sitter to parse source code. The parser must be generated before compiling the project.

From the repository root:

```bash
cd grammar
tree-sitter generate
cd ..
```

### Configuring the build

Configure a release-optimised build using Meson:

```bash
meson setup build --buildtype=release
```

Meson automatically selects the available compiler.

To explicitly select GCC 15:

```bash
CC=gcc-15 CXX=g++-15 meson setup build --buildtype=release
```

Alternatively, to select Clang:

```bash
CC=clang CXX=clang++ meson setup build --buildtype=release
```

These are alternative configuration commands. Only one is required.

### Compiling

```bash
meson compile -C build
```

The resulting executable is located at:

```text
build/shl
```

### Running the tests

To verify the build, run the automated test suite:

```bash
meson test -C build --print-errorlogs
```

This runs both the C++ unit tests and shl's own script-based self-tests.

### Installing the compiled executable

Install the executable for the current user:

```bash
mkdir -p ~/.local/bin
install -m 755 build/shl ~/.local/bin/shl
```

Alternatively, install it system-wide:

```bash
sudo install -m 755 build/shl /usr/local/bin/shl
```

### Building a distributable executable

For binary distribution on Linux, shl provides the `portable_release` Meson option.

```bash
meson setup build-portable \
    --buildtype=release \
    -Dportable_release=true \
    -Ddefault_library=static \
    --force-fallback-for=fmt,tree-sitter
```

Compile and test the executable:

```bash
meson compile -C build-portable
meson test -C build-portable --print-errorlogs
```

This configuration statically links Tree-sitter, fmt and the C++ runtime when using the supported Linux release toolchain.

The resulting executable still dynamically links glibc. Its compatibility with other Linux distributions therefore depends on the glibc version required by the compiled binary.

## Verifying the installation

Create a file named `hello.shl` containing:

```shl
println("Hello from shl");
```

Execute the script:

```bash
shl hello.shl
```

The expected output is:

```text
Hello from shl
```

You are now ready to start writing shl scripts.

Continue to [First Script](first_script.md) to learn how to write and execute your first script.

## Uninstalling

If shl was installed for the current user:

```bash
rm ~/.local/bin/shl
```

If shl was installed system-wide:

```bash
sudo rm /usr/local/bin/shl
```

shl does not require a background service or additional runtime installation.
