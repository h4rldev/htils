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
  and C11 atomic aliases.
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
- JSON parsing and writing: strict RFC 8259 and JSONC parsing into an
  arena-owned tagged value tree, optional exact big-number tokens, and compact
  or pretty writing with shortest round-trip reals and optional comments.
- KDL v2 parsing, validation, and writing: a streaming pull parser, an
  allocation-light syntax validator, and a strict KDL v2 emitter with a
  caller-supplied source rewrite hook for dialects.
- A platform thread layer and worker pool / task system (thread-safe builds
  only).
- A tiny test framework with equality assertions.

The API reference is generated with Doxygen and published at
<https://htils.h4rl.dev>; the source headers under `./include` carry the same
documentation.

## Files

### htils

`htils.h` is the umbrella header; define `HTILS_USE_ALL`,
`HTILS_USE_MUSTHAVES`, or a per-module `HTILS_USE_*` selector (including
`HTILS_USE_MATH` and `HTILS_USE_ATOMIC_TYPES`) to include the headers you need.

> Basic types

`htils/basictypes.h` (header-only).

> Atomic types

`htils/atomic_types.h` (header-only).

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

> JSON

`htils/json.h` / `htils/json.c`.

> KDL

`htils/kdl.h` / `htils/kdl.c`.

> XML

`htils/xml.h` / `htils/xml.c`.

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
- Optional: `doxygen` and `pandoc` to regenerate the docs, or Nix for the
  flake packages and dev shell

### How to build

```
conjure as htils-release build          # shared library
conjure as htils-release-static build   # static library
conjure as htils-debug build            # debug static library
```

Artifacts are written under `lib/<profile>/`.

Thread-safe builds define `HTILS_THREAD_SAFE` and use the `-threadsafe`
profiles:

```
conjure as htils-release-threadsafe build
conjure as htils-release-static-threadsafe build
conjure as htils-debug-threadsafe build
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

The documentation is generated with `bash scripts/gen-docs.sh`: Doxygen writes
the HTML site into `./doc/html`, and Pandoc converts the DocBook XML into the
Markdown API pages under `./docs/api`.

## Todos

- [x] Nix package.
- [ ] Examples.
- [ ] More features.

## License

This project is licensed under the BSD 3-Clause License - see the
[LICENSE](LICENSE) file for details.
