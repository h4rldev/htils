# include/htils/file.h File Reference

include/htils/file.h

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

file_size

file.h

file.h

file_size

`u64 file_size (const string * path)`

Gets the size of a file at `path`.

Opens the file and defers to file_size_stream().

<div class="formalpara">

<div class="title">

Precondition

</div>

`path` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                          |
|------|------------------------------------------|
| path | The path to the file to get the size of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The size of the file in bytes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

file_size_stream()

</div>

### file_size_stream()

file_size_stream

file.h

file.h

file_size_stream

`u64 file_size_stream (FILE * stream)`

Gets the size of a file from a file stream.

Reads the size with `fstat()`, after converting `stream` into a file descriptor with `fileno()`, and returns the `st_size` field of the stat structure.

`fstat()` and `fileno()` are aliases:

- Linux and macOS: fstat() and fileno().

- Windows: \_fstati64() and \_fileno().

<div class="formalpara">

<div class="title">

Precondition

</div>

`stream` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                     |
|--------|-------------------------------------|
| stream | The file stream to get the size of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The size of the file in bytes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

fstat(), fileno(), \_fstati64(), \_fileno().

</div>

### read_file()

read_file

file.h

file.h

read_file

`string * read_file (arena_t * arena, const string * path)`

Reads the contents of a file at `path` into a string.

Opens the file and defers to read_file_from_stream().

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                          |
|-------|------------------------------------------|
| arena | The arena to allocate the contents from. |
| path  | The path to the file to read.            |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string containing the contents of the file, or `null` when the file is empty.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

read_file_from_stream()

</div>

### read_file_bytes()

read_file_bytes

file.h

file.h

read_file_bytes

`string * read_file_bytes (arena_t * arena, const string * path, const u64 bytes)`

Reads `bytes` from the file at `path` into a string.

Opens the file and defers to read_file_from_stream_bytes().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `path` must be valid and cannot be `null`.

- The file must contain at least `bytes`.

- `bytes` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                          |
|-------|------------------------------------------|
| arena | The arena to allocate the contents from. |
| path  | The path to the file to read.            |
| bytes | The number of bytes to read.             |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string containing exactly `bytes`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

read_file_from_stream_bytes()

</div>

### read_file_from_stream()

read_file_from_stream

file.h

file.h

read_file_from_stream

`string * read_file_from_stream (arena_t * arena, FILE * stream)`

Reads the contents of a file from `stream` into a string.

Reads `stream` to EOF with `fread()` and returns the bytes as a string, with the byte count in its `len`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `stream` must be valid and cannot be `null`.

- `stream` should be open with `"rb"`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                          |
|--------|------------------------------------------|
| arena  | The arena to allocate the contents from. |
| stream | The file stream to read from.            |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string containing the contents of the file, or `null` when the stream has no bytes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

fread()

</div>

### read_file_from_stream_bytes()

read_file_from_stream_bytes

file.h

file.h

read_file_from_stream_bytes

`string * read_file_from_stream_bytes (arena_t * arena, FILE * stream, const u64 bytes)`

Reads `bytes` from `stream` into a string.

Allocates a block of `bytes` from `arena` and reads exactly `bytes` into it with `fread()`; aborts when the read is incomplete.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `stream` must be valid and cannot be `null`.

- `stream` should be open with `"rb"`.

- `stream` must contain at least `bytes`.

- `bytes` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                          |
|--------|------------------------------------------|
| arena  | The arena to allocate the contents from. |
| stream | The file stream to read from.            |
| bytes  | The number of bytes to read.             |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string containing exactly `bytes`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

fread()

</div>

### write_to_file()

write_to_file

file.h

file.h

write_to_file

`u64 write_to_file (const string * path, const string * contents)`

Writes `contents` to the file at `path`.

Opens the file and defers to write_to_file_stream().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `path` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                   |
|----------|-----------------------------------|
| path     | The path to the file to write to. |
| contents | The string to write to the file.  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of bytes written.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

write_to_file_stream()

</div>

### write_to_file_bytes()

write_to_file_bytes

file.h

file.h

write_to_file_bytes

`u64 write_to_file_bytes (const string * path, const string * contents, const u64 bytes)`

Writes `bytes` from `contents` to the file at `path`.

Opens the file and defers to write_to_file_stream_bytes().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `path` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

- `contents` must contain at least `bytes`.

- `bytes` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                   |
|----------|-----------------------------------|
| path     | The path to the file to write to. |
| contents | The string to write to the file.  |
| bytes    | The number of bytes to write.     |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of bytes written.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

write_to_file_stream_bytes()

</div>

### write_to_file_stream()

write_to_file_stream

file.h

file.h

write_to_file_stream

`u64 write_to_file_stream (FILE * stream, const string * contents)`

Writes `contents` to `stream`.

Writes the `len` bytes of `contents` with `fwrite()`; aborts when the write is incomplete.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `stream` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

- `stream` should be open with `"wb"`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                  |
|----------|----------------------------------|
| stream   | The file stream to write to.     |
| contents | The string to write to the file. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of bytes written.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

fwrite()

</div>

### write_to_file_stream_bytes()

write_to_file_stream_bytes

file.h

file.h

write_to_file_stream_bytes

`u64 write_to_file_stream_bytes (FILE * stream, const string * contents, const u64 bytes)`

Writes `bytes` from `contents` to `stream`.

Writes `bytes` from `contents` with `fwrite()`; aborts when the write is incomplete.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `stream` and `contents` must be valid and cannot be `null`.

- `contents` must not be empty.

- `contents` must contain at least `bytes`.

- `stream` should be open with `"wb"`.

- `bytes` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                  |
|----------|----------------------------------|
| stream   | The file stream to write to.     |
| contents | The string to write to the file. |
| bytes    | The number of bytes to write.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of bytes written.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

fwrite()

</div>
