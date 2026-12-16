# htils

A set of small utilities for C, primarily targeting Linux, with macOS and
Windows support as well.

## Table of Contents

<!-- START doctoc generated TOC please keep comment here to auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->

- [Features](#features)
- [Files](#files)
  - [htils](#htils)
- [Building](#building)
  - [Prerequisites](#prerequisites)
  - [How to build](#how-to-build)
- [Todos](#todos)
- [License](#license)

<!-- END doctoc generated TOC please keep comment here to auto update -->

## Features

- Basic type aliases (`u8`-`u64`, `i8`-`i64`, `b32`, `cstr`, `ucstr`, `null`)
  and atomic aliases for thread-safe builds.
- A small reserve-and-commit arena allocator, with scoped temporary arenas and
  usage statistics.
- A string type over unsigned 8-bit integers with slice views, search, replace,
  trim, and case helpers, plus an amortized `string_builder_t`.
- An assert that calls `exit()` instead of `abort()`.
- A string-keyed hash map with tombstones and iteration.
- In-place sorting: unstable introsort and stable powersort, with dynamic array
  and string array helpers.
- Single-precision math: `vec2`, `vec3`, `vec4`, `quat`, column-major `mat4`,
  and scalar helpers.
- Path manipulation: dirname, basename, stem, extension, canonical, join,
  normalize, directory listing, and existence checks.
- Type-agnostic dynamic arrays.
- File IO for whole files, streams, and byte prefixes.
- A small CLI parser with short and long options, automatic `-h`, and usage
  output.
- A `.env` parser with `export` prefixes, `$VAR`/`${VAR}`/`${VAR:-default}`
  expansion, and quoting rules.
- A platform thread layer and worker pool / task system (thread-safe builds
  only).
- A tiny test framework with equality assertions.

The API reference is generated with Doxygen and published at
<https://htils.h4rl.dev>; the source headers under `./include` carry the same
documentation.

## Files

### htils

`htils.h` is the umbrella header; define `HTILS_USE_ALL`,
`HTILS_USE_MUSTHAVES`, or a per-module `HTILS_USE_*` selector to include the
headers you need.

> Basic types

`htils/basictypes.h` (header-only).

> Atomic types

`htils/atomic_types.h` (header-only, for thread-safe builds).

> Arena allocator

`htils/arena.h` / `htils/arena.c`.

> Assert

`htils/assert.h` / `htils/assert.c`.

> Strings

`htils/string.h` / `htils/string.c`.

> String builder

`htils/string_builder.h` / `htils/string_builder.c`.

> String map

`htils/stringmap.h` / `htils/stringmap.c`.

> Sorting

`htils/sort.h` / `htils/sort.c`.

> Math

`htils/math.h` / `htils/math.c`.

> Path manipulation

`htils/path.h` / `htils/path.c`.

> Dynamic arrays

`htils/darray.h` (header-only).

> File IO

`htils/file.h` / `htils/file.c`.

> CLI parser

`htils/cli.h` / `htils/cli.c`.

> `.env` parser

`htils/dotenv.h` / `htils/dotenv.c`.

> Threads

`htils/thread.h` / `htils/thread.c` (thread-safe builds only).

> Workers

`htils/worker.h` / `htils/worker.c` (thread-safe builds only).

> Test framework

`htils/test.h` (header-only).

## Building

### Prerequisites

- A C compiler supported by Conjure (GCC or Clang; MSVC for the `*-msvc`
  profiles)
- [conjure](https://codeberg.org/h4rl/conjure)
- Optional: `doxygen` for the documentation site, or Nix for the flake
  packages and dev shell

### How to build

```
conjure build -p htils-release          # shared library
conjure build -p htils-release-static   # static library
conjure build -p htils-debug            # debug static library
```

Artifacts are written under `lib/<profile>/`.

Thread-safe builds define `HTILS_THREAD_SAFE` and use the `-threadsafe`
profiles:

```
conjure build -p htils-release-threadsafe
conjure build -p htils-release-static-threadsafe
conjure build -p htils-debug-threadsafe
```

Platform-specific profiles mirror these for MSVC (`htils-*-msvc*`), macOS
debug (`htils-debug-macos*`), and MinGW debug (`htils-debug-mingw*`).

Run the test suite with:

```
conjure as htils-debug test
conjure as htils-debug-threadsafe test
```

With Nix, `nix build .#htils-debug` and
`nix build .#htils-debug-threadsafe` build and run the matching test suite, and
`nix develop` opens the dev shell.

The documentation site is generated with `doxygen` into `./doc/html`.

## Todos

- [x] Nix package.
- [ ] Examples.
- [ ] More features.

## License

This project is licensed under the BSD 3-Clause License - see the
[LICENSE](LICENSE) file for details.
