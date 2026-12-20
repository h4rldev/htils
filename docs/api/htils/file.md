# include/htils/file.h File Reference

File reading, writing, and size helpers.

    #include <stdio.h>
    #include <sys/stat.h>
    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Functions

- u64 file_size_stream (FILE \*stream)

  Gets the size of a file from a file stream.

- u64 file_size (const string \*path)

  Gets the size of a file at `path`.

- string \* read_file_from_stream (arena_t \*arena, FILE \*stream)

  Reads the contents of a file from `stream` into a string.

- string \* read_file (arena_t \*arena, const string \*path)

  Reads the contents of a file at `path` into a string.

- string \* read_file_from_stream_bytes (arena_t \*arena, FILE \*stream, const u64 bytes)

  Reads `bytes` from `stream` into a string.

- string \* read_file_bytes (arena_t \*arena, const string \*path, const u64 bytes)

  Reads `bytes` from the file at `path` into a string.

- u64 write_to_file_stream (FILE \*stream, const string \*contents)

  Writes `contents` to `stream`.

- u64 write_to_file (const string \*path, const string \*contents)

  Writes `contents` to the file at `path`.

- u64 write_to_file_stream_bytes (FILE \*stream, const string \*contents, const u64 bytes)

  Writes `bytes` from `contents` to `stream`.

- u64 write_to_file_bytes (const string \*path, const string \*contents, const u64 bytes)

  Writes `bytes` from `contents` to the file at `path`.

## Detailed Description

File reading, writing, and size helpers.

## Function Documentation

### file_size()

`u64 file_size (const string * path)`

Gets the size of a file at `path`.

Opens the file with `fopen()` and defers to file_size_stream(). Terminates the program with `exit(1)` through htils_assert() when the file cannot be opened.

**Precondition**

- `path` must be valid and cannot be `null`.

- `path` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path | The path to the file to get the size of. |

**Returns**

The size of the file in bytes.

**See also**

file_size_stream()

### file_size_stream()

`u64 file_size_stream (FILE * stream)`

Gets the size of a file from a file stream.

Reads the size with `fstat()`, after converting `stream` into a file descriptor with `fileno()`, and returns the `st_size` field of the stat structure.

`fstat()` and `fileno()` are aliases:

- Linux and macOS: fstat() and fileno().

- Windows: \_fstati64() and \_fileno().

**Precondition**

`stream` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| stream | The file stream to get the size of. |

**Returns**

The size of the file in bytes.

**See also**

fstat(), fileno(), \_fstati64(), \_fileno().

### read_file()

`string * read_file (arena_t * arena, const string * path)`

Reads the contents of a file at `path` into a string.

Opens the file with `fopen()` and defers to read_file_from_stream(). Terminates the program with `exit(1)` through htils_assert() when the file cannot be opened.

**Precondition**

- `arena` and `path` must be valid and cannot be `null`.

- `path` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the contents from. |
| path  | The path to the file to read.            |

**Returns**

A string containing the contents of the file, or `null` when the file is empty.

**See also**

read_file_from_stream()

### read_file_bytes()

`string * read_file_bytes (arena_t * arena, const string * path, const u64 bytes)`

Reads `bytes` from the file at `path` into a string.

Opens the file with `fopen()` and defers to read_file_from_stream_bytes(). Terminates the program with `exit(1)` through htils_assert() when the file cannot be opened.

**Precondition**

- `arena` and `path` must be valid and cannot be `null`.

- `path` must not be empty.

- The file must contain at least `bytes`.

- `bytes` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the contents from. |
| path  | The path to the file to read.            |
| bytes | The number of bytes to read.             |

**Returns**

A string containing exactly `bytes`.

**See also**

read_file_from_stream_bytes()

### read_file_from_stream()

`string * read_file_from_stream (arena_t * arena, FILE * stream)`

Reads the contents of a file from `stream` into a string.

Gets the file size with file_size_stream(), allocates a string of that many bytes, and reads it with `fread()`. Because the size is the size of the whole file, `stream` must be positioned at offset 0; reading from any later offset gets fewer bytes than expected.

> [!NOTE]
> An incomplete read, such as when `stream` is not at offset 0 or `fstat()` does not reflect the readable data, terminates the program with `exit(1)` through htils_assert().

**Precondition**

- `arena` and `stream` must be valid and cannot be `null`.

- `stream` should be open with `"rb"`.

- `stream` must be positioned at offset 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena to allocate the contents from. |
| stream | The file stream to read from.            |

**Returns**

A string containing the contents of the file, or `null` when the file size is 0.

**See also**

file_size_stream(), fread()

### read_file_from_stream_bytes()

`string * read_file_from_stream_bytes (arena_t * arena, FILE * stream, const u64 bytes)`

Reads `bytes` from `stream` into a string.

Allocates a block of `bytes` from `arena` and reads exactly `bytes` into it with `fread()`; terminates the program with `exit(1)` through htils_assert() when the read is incomplete.

**Precondition**

- `arena` and `stream` must be valid and cannot be `null`.

- `stream` should be open with `"rb"`.

- `stream` must contain at least `bytes`.

- `bytes` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena to allocate the contents from. |
| stream | The file stream to read from.            |
| bytes  | The number of bytes to read.             |

**Returns**

A string containing exactly `bytes`.

**See also**

fread()

### write_to_file()

`u64 write_to_file (const string * path, const string * contents)`

Writes `contents` to the file at `path`.

Opens the file with `fopen()` and defers to write_to_file_stream(). Terminates the program with `exit(1)` through htils_assert() when the file cannot be opened.

**Precondition**

- `path` and `contents` must be valid and cannot be `null`.

- `path` must not be empty.

- `contents` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path     | The path to the file to write to. |
| contents | The string to write to the file.  |

**Returns**

The number of bytes written.

**See also**

write_to_file_stream()

### write_to_file_bytes()

`u64 write_to_file_bytes (const string * path, const string * contents, const u64 bytes)`

Writes `bytes` from `contents` to the file at `path`.

Opens the file with `fopen()` and defers to write_to_file_stream_bytes(). Terminates the program with `exit(1)` through htils_assert() when the file cannot be opened.

**Precondition**

- `path` and `contents` must be valid and cannot be `null`.

- `path` must not be empty.

- `contents` must not be empty.

- `contents` must contain at least `bytes`.

- `bytes` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path     | The path to the file to write to. |
| contents | The string to write to the file.  |
| bytes    | The number of bytes to write.     |

**Returns**

The number of bytes written.

**See also**

write_to_file_stream_bytes()

### write_to_file_stream()

`u64 write_to_file_stream (FILE * stream, const string * contents)`

Writes `contents` to `stream`.

Writes the `len` bytes of `contents` with `fwrite()`; terminates the program with `exit(1)` through htils_assert() when the write is incomplete.

**Precondition**

- `stream` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

- `stream` should be open with `"wb"`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| stream   | The file stream to write to.     |
| contents | The string to write to the file. |

**Returns**

The number of bytes written.

**See also**

fwrite()

### write_to_file_stream_bytes()

`u64 write_to_file_stream_bytes (FILE * stream, const string * contents, const u64 bytes)`

Writes `bytes` from `contents` to `stream`.

Writes `bytes` from `contents` with `fwrite()`; terminates the program with `exit(1)` through htils_assert() when the write is incomplete.

**Precondition**

- `stream` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

- `contents` must contain at least `bytes`.

- `stream` should be open with `"wb"`.

- `bytes` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| stream   | The file stream to write to.     |
| contents | The string to write to the file. |
| bytes    | The number of bytes to write.    |

**Returns**

The number of bytes written.

**See also**

fwrite()

