# include/htils/path.h File Reference

include/htils/path.h

Path, directory, and file-system helpers.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Data Structures

- struct dir_entry

  One entry returned by list_dir().

## Typedefs

- typedef struct dir_entry dir_entry_t

  One entry returned by list_dir().

## Functions

- string \* path_canonical (arena_t \*arena, const string \*path)

  Gets the absolute/canonical path of `path`.

- string \* path_basename (arena_t \*arena, const string \*path)

  Gets the final component of `path:` the file name, or the last directory.

- string \* path_dirname (arena_t \*arena, const string \*path)

  Gets the dirname of `path`.

- string \* path_extension (arena_t \*arena, const string \*path)

  Gets the extension of `path`.

- string \* path_stem (arena_t \*arena, const string \*path)

  Gets the stem of `path`.

- string \* path_join (arena_t \*arena, const string \*first, const string \*second)

  Joins `first` and `second`.

- string \* path_normalize (arena_t \*arena, const string \*path)

  Normalizes `path` lexically.

- dir_entry_t \* list_dir (arena_t \*arena, const string \*path)

  Lists the entries of the directory at `path`.

- b32 make_dir (const string \*path)

  Makes a directory.

- b32 does_path_exist (const string \*path)

  Checks whether the path exists.

- b32 path_remove (const string \*path)

  Removes a file or directory at `path`.

## Detailed Description

Path, directory, and file-system helpers.

## Typedef Documentation

### dir_entry_t

dir_entry_t

path.h

path.h

dir_entry_t

`typedef struct dir_entry dir_entry_t`

One entry returned by list_dir().

The name has no path prefix, and a separate flag carries the type, so a caller does not have to check the filesystem again to tell files and directories apart.

## Function Documentation

### does_path_exist()

does_path_exist

path.h

path.h

does_path_exist

`b32 does_path_exist (const string * path)`

Checks whether the path exists.

Checks `path` with:

- Linux and macOS: stat().

- Windows: GetFileAttributes().

<div class="formalpara">

<div class="title">

Precondition

</div>

`path` must be valid and cannot be `null`; it must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                    |
|------|--------------------|
| path | The path to check. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the path exists, false if it doesn't.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

stat(), GetFileAttributes().

</div>

### list_dir()

list_dir

path.h

path.h

list_dir

`dir_entry_t * list_dir (arena_t * arena, const string * path)`

Lists the entries of the directory at `path`.

Reads the directory with readdir() on Linux and macOS, or FindFirstFileA() on Windows, and appends one dir_entry_t per entry, skipping `.` and `..`. When `readdir()` reports `DT_UNKNOWN`, the type is read with fstatat() instead. The order is the one the platform returns; sort the result with da_sort() when order matters.

> [!NOTE]
> The array and every name are arena-owned; nothing is freed individually.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty, and it must name a directory.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| arena | The arena to allocate from. |
| path  | The directory to list.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The entries as a darray, or `null` when the directory cannot be opened. An empty directory returns an empty darray, so test with da_len() rather than against `null`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

path_join(), path_normalize(), da_len().

</div>

### make_dir()

make_dir

path.h

path.h

make_dir

`b32 make_dir (const string * path)`

Makes a directory.

Creates the directory at `path` with:

- Linux and macOS: mkdir().

- Windows: CreateDirectory().

<div class="formalpara">

<div class="title">

Precondition

</div>

`path` must be valid and cannot be `null`; it must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                    |
|------|------------------------------------|
| path | The path to the directory to make. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the directory was made, false if it failed.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

mkdir(), CreateDirectory().

</div>

### path_basename()

path_basename

path.h

path.h

path_basename

`string * path_basename (arena_t * arena, const string * path)`

Gets the final component of `path:` the file name, or the last directory.

Trims trailing separators, finds the last component with pointer arithmetic, and copies it into a new string.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                  |
|-------|----------------------------------|
| arena | The arena to allocate from.      |
| path  | The path to get the basename of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The basename of the path, or `null` if it has no final component.

</div>

### path_canonical()

path_canonical

path.h

path.h

path_canonical

`string * path_canonical (arena_t * arena, const string * path)`

Gets the absolute/canonical path of `path`.

Resolves `path` with realpath(), or `_fullpath()` on Windows, and copies the result into a new string.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                       |
|-------|---------------------------------------|
| arena | The arena to allocate from.           |
| path  | The path to get the absolute path of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The absolute path, or `null` if the path cannot be resolved.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

realpath(), arena_alloc().

</div>

### path_dirname()

path_dirname

path.h

path.h

path_dirname

`string * path_dirname (arena_t * arena, const string * path)`

Gets the dirname of `path`.

Trims trailing separators and the last component, then copies what remains into a new string. Returns `"."` when `path` has no directory part, and the separator itself for a path one level below a root.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                 |
|-------|---------------------------------|
| arena | The arena to allocate from.     |
| path  | The path to get the dirname of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The dirname of the path.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc().

</div>

### path_extension()

path_extension

path.h

path.h

path_extension

`string * path_extension (arena_t * arena, const string * path)`

Gets the extension of `path`.

Finds the last `.` in the final component and copies it and the text after it into a new string.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                   |
|-------|-----------------------------------|
| arena | The arena to allocate from.       |
| path  | The path to get the extension of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The extension of `path` including the dot, or `null` if it has none.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc().

</div>

### path_join()

path_join

path.h

path.h

path_join

`string * path_join (arena_t * arena, const string * first, const string * second)`

Joins `first` and `second`.

Inserts a separator between the paths when neither has one, and collapses the separator when both have one. The inserted separator is the platform's native one, `/` on Linux and macOS and `\\endiskip` on Windows.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena`, `first`, and `second` must be valid and cannot be `null`; `first` and `second` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                             |
|--------|-----------------------------|
| arena  | The arena to allocate from. |
| first  | The first path to join.     |
| second | The second path to join.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The joined path.

</div>

### path_normalize()

path_normalize

path.h

path.h

path_normalize

`string * path_normalize (arena_t * arena, const string * path)`

Normalizes `path` lexically.

Removes repeated separators and `.` components, folds `..` into the previous component, keeps the root, and drops a trailing separator unless the result is the root itself. The root is `/` or `//` for a POSIX path, `C:` or `C:/` for a drive path, and `\\server\share` for a UNC path. A relative path that folds to nothing becomes `"."`. Separators are written as the platform's native one: `/` on Linux and macOS, `\\endiskip` on Windows.

The filesystem is never touched, so `..` is folded as text and symlinks are not resolved; use path_canonical() when the real target matters.

> [!NOTE]
> `"a/../.."` becomes `".."`, and `"/.."` becomes `"/"`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| arena | The arena to allocate from. |
| path  | The path to normalize.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A new normalized path.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

path_canonical(), path_join().

</div>

### path_remove()

path_remove

path.h

path.h

path_remove

`b32 path_remove (const string * path)`

Removes a file or directory at `path`.

Removes `path` with:

- Linux and macOS: remove().

- Windows: DeleteFileA() for a file, or RemoveDirectoryA() for a directory. Nothing goes to the Recycle Bin, matching `remove()`.

> [!NOTE]
> A directory must be empty, on every platform.

<div class="formalpara">

<div class="title">

Precondition

</div>

`path` must be valid and cannot be `null`; it must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                     |
|------|---------------------|
| path | The path to remove. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the path was removed, false if it failed.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

remove(), DeleteFileA().

</div>

### path_stem()

path_stem

path.h

path.h

path_stem

`string * path_stem (arena_t * arena, const string * path)`

Gets the stem of `path`.

Trims `path` to its stem: the basename without the final extension, via pointer arithmetic, allocating the result with arena_alloc().

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                              |
|-------|------------------------------|
| arena | The arena to allocate from.  |
| path  | The path to get the stem of. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The stem of the path, or `null` if it has no stem.

</div>
