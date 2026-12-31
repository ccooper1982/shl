# Installation

shl can be installed using a prebuilt binary or built from source.

## Platform requirements

Prebuilt binaries are currently available for:

- Linux
- x86-64 architecture
- glibc 2.38 or newer

To check the installed version of glibc, run:

```bash
ldd --version
```

## Installing a prebuilt binary

Prebuilt binaries are available from the [GitHub Releases](https://github.com/ccooper1982/shl/releases) page.

### Download

Download the release archive and its corresponding SHA-256 checksum file.

For example, to download v0.1.1:

```bash
VERSION=0.1.1

curl -fLO "https://github.com/ccooper1982/shl/releases/download/v${VERSION}/shl-${VERSION}-linux-x86_64.tar.gz"

curl -fLO "https://github.com/ccooper1982/shl/releases/download/v${VERSION}/SHA256SUMS"
```

### Verify the download

Verify the integrity of the downloaded archive:

```bash
sha256sum -c SHA256SUMS
```

The verification should report `OK`.

### Extract the archive

```bash
tar -xzf "shl-${VERSION}-linux-x86_64.tar.gz"
```

The archive contains the shl executable, README and applicable licence files.

### Install the executable

To install shl for the current user:

```bash
mkdir -p ~/.local/bin

install -m 755 \
    "shl-${VERSION}-linux-x86_64/shl" \
    ~/.local/bin/shl
```

Ensure that `~/.local/bin` is included in your `PATH`.

Alternatively, to install shl system-wide:

```bash
sudo install -m 755 \
    "shl-${VERSION}-linux-x86_64/shl" \
    /usr/local/bin/shl
```

!!! note
    Installing shl system-wide does not require running scripts with elevated privileges. Running shl as root is currently not supported.

## Building from source

shl is implemented in C++23 and uses Meson as its build system.

### Build requirements

The following tools are required:

- A compatible C++23 compiler and standard library, such as GCC 15 or newer.
- A C compiler.
- Meson.
- Ninja.
- Tree-sitter CLI.
- Git.

The required C and C++ library dependencies are managed through Meson.

### Obtain the source code

```bash
git clone https://github.com/ccooper1982/shl.git
cd shl
```

To build a specific release, check out its corresponding tag:

```bash
git checkout v0.1.1
```

### Generate the parser

The shl parser is generated using Tree-sitter.

```bash
cd grammar
tree-sitter generate
cd ..
```

### Configure and build

Configure a release build:

```bash
meson setup build --buildtype=release
```

Compile shl:

```bash
meson compile -C build
```

The resulting executable is located at `build/shl`.

### Run the tests

Before installing, it is recommended that you run the test suite:

```bash
meson test -C build --print-errorlogs
```

### Install the executable

To install the locally built executable for the current user:

```bash
mkdir -p ~/.local/bin
install -m 755 build/shl ~/.local/bin/shl
```

## Uninstalling shl

If shl was installed for the current user:

```bash
rm ~/.local/bin/shl
```

If shl was installed system-wide:

```bash
sudo rm /usr/local/bin/shl
```

## Next steps

Once shl is installed, see [Running Scripts](running.md) for information on executing scripts and supplying command-line arguments.

To begin learning the language, see [Your First Script](first_script.md).
