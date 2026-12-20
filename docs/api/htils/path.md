# include/htils/path.h File Reference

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

`typedef struct dir_entry dir_entry_t`

One entry returned by list_dir().

The name has no path prefix, and a separate flag carries the type, so a caller does not have to check the filesystem again to tell files and directories apart.

## Function Documentation

### does_path_exist()

`b32 does_path_exist (const string * path)`

Checks whether the path exists.

Checks `path` with:

- Linux and macOS: stat().

- Windows: GetFileAttributes().

**Precondition**

`path` must be valid and cannot be `null`; it must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path | The path to check. |

**Returns**

True if the path exists, false if it doesn't.

**See also**

stat(), GetFileAttributes().

### list_dir()

`dir_entry_t * list_dir (arena_t * arena, const string * path)`

Lists the entries of the directory at `path`.

Reads the directory with readdir() on Linux and macOS, or FindFirstFileA() on Windows, and appends one dir_entry_t per entry, skipping `.` and `..`. When `readdir()` reports `DT_UNKNOWN`, the type is read with fstatat() instead. The order is the one the platform returns; sort the result with da_sort() when order matters.

> [!NOTE]
> The array and every name are arena-owned; nothing is freed individually.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty, and it must name a directory.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from. |
| path  | The directory to list.      |

**Returns**

The entries as a darray, or `null` when the directory cannot be opened. An empty directory returns an empty darray, so test with da_len() rather than against `null`.

**See also**

path_join(), path_normalize(), da_len().

### make_dir()

`b32 make_dir (const string * path)`

Makes a directory.

Creates the directory at `path` with:

- Linux and macOS: mkdir().

- Windows: CreateDirectory().

**Precondition**

`path` must be valid and cannot be `null`; it must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path | The path to the directory to make. |

**Returns**

True if the directory was made, false if it failed.

**See also**

mkdir(), CreateDirectory().

### path_basename()

`string * path_basename (arena_t * arena, const string * path)`

Gets the final component of `path:` the file name, or the last directory.

Trims trailing separators, finds the last component with pointer arithmetic, and copies it into a new string.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.      |
| path  | The path to get the basename of. |

**Returns**

The basename of the path, or `null` if it has no final component.

### path_canonical()

`string * path_canonical (arena_t * arena, const string * path)`

Gets the absolute/canonical path of `path`.

Resolves `path` with realpath(), or `_fullpath()` on Windows, and copies the result into a new string.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.           |
| path  | The path to get the absolute path of. |

**Returns**

The absolute path, or `null` if the path cannot be resolved.

**See also**

realpath(), arena_alloc().

### path_dirname()

`string * path_dirname (arena_t * arena, const string * path)`

Gets the dirname of `path`.

Trims trailing separators and the last component, then copies what remains into a new string. Returns `"."` when `path` has no directory part, and the separator itself for a path one level below a root.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.     |
| path  | The path to get the dirname of. |

**Returns**

The dirname of the path.

**See also**

arena_alloc().

### path_extension()

`string * path_extension (arena_t * arena, const string * path)`

Gets the extension of `path`.

Finds the last `.` in the final component and copies it and the text after it into a new string. A dot at the start or end of the component does not count, so `.bashrc` and `foo.` have no extension.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.       |
| path  | The path to get the extension of. |

**Returns**

The extension of `path` including the dot, or `null` when the final component has no dot or its last dot is the first or last byte.

**See also**

arena_alloc().

### path_join()

`string * path_join (arena_t * arena, const string * first, const string * second)`

Joins `first` and `second`.

Inserts a separator between the paths when neither has one, and collapses the separator when both have one. The inserted separator is the platform's native one, `/` on Linux and macOS and `\` on Windows.

**Precondition**

`arena`, `first`, and `second` must be valid and cannot be `null`; `first` and `second` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena to allocate from. |
| first  | The first path to join.     |
| second | The second path to join.    |

**Returns**

The joined path.

### path_normalize()

`string * path_normalize (arena_t * arena, const string * path)`

Normalizes `path` lexically.

Removes repeated separators and `.` components, folds `..` into the previous component, keeps the root, and drops a trailing separator unless the result is the root itself. The root is `/` or `//` for a POSIX path, `C:` or `C:/` for a drive path, and a leading pair of separators (`\\` on Windows). A UNC `\\server\share` prefix is not treated as a single root: `server` and `share` are ordinary components, so `..` can fold them. A relative path that folds to nothing becomes `"."`. Separators are written as the platform's native one: `/` on Linux and macOS, `\` on Windows.

The filesystem is never touched, so `..` is folded as text and symlinks are not resolved; use path_canonical() when the real target matters.

``` c
string *clean = path_normalize(arena,
    string_from_cstr(arena, "a/b/../c/./d/"));
// "a/c/d" on Linux and macOS
```

> [!NOTE]
> `"a/../.."` becomes `".."`, and `"/.."` becomes `"/"`.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from. |
| path  | The path to normalize.      |

**Returns**

A new normalized path.

**See also**

path_canonical(), path_join().

### path_remove()

`b32 path_remove (const string * path)`

Removes a file or directory at `path`.

Removes `path` with:

- Linux and macOS: remove().

- Windows: DeleteFileA() for a file, or RemoveDirectoryA() for a directory. Nothing goes to the Recycle Bin, matching `remove()`.

> [!NOTE]
> A directory must be empty, on every platform.

**Precondition**

`path` must be valid and cannot be `null`; it must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path | The path to remove. |

**Returns**

True if the path was removed, false if it failed.

**See also**

remove(), DeleteFileA().

### path_stem()

`string * path_stem (arena_t * arena, const string * path)`

Gets the stem of `path`.

Trims trailing separators, takes the final component, and removes the last `.` and the text after it, allocating the result with arena_alloc(). A leading dot is kept, while a trailing dot is stripped: `.bashrc` stays `.bashrc`, and `foo.` becomes `foo`.

**Precondition**

`arena` and `path` must be valid and cannot be `null`; `path` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.  |
| path  | The path to get the stem of. |

**Returns**

The stem of the path, or `null` when the final component is empty, such as a root or a path made only of separators.

