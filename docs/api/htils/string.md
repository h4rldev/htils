# include/htils/string.h File Reference

include/htils/string.h

Arena-owned strings with slicing and manipulation helpers.

    #include <htils/arena.h>
    #include <htils/basictypes.h>

## Data Structures

- struct \_string

  A string.

## Macros

- \#define print_string   ".\*s"

- \#define print_string_arg(string)

- \#define HTILS_STR(base)

## Typedefs

- typedef struct \_string string

  A string.

- typedef string string_slice

  A non-owning view of a string.

## Functions

- string \* string_new (arena_t \*arena, const u64 len)

  Creates a new string.

- string \* string_from_cstr (arena_t \*arena, const cstr \*base)

  Creates a string from a C-string.

- string_slice string_slice_from_cstr (u8 \*base, u64 len)

  Creates a string_slice from a C-string.

- string_slice string_slice_from_string (string \*str)

  Creates a string_slice from a string.

- cstr \* string_to_cstr (const string \*str)

  Converts a string to a cstr.

- cstr \* string_dup_to_cstr (arena_t \*arena, const string \*from)

  Copies a string into a null-terminated cstr in `arena`.

- string \* string_dup (arena_t \*arena, const string \*from)

  Duplicates `from` to a new string.

- u64 string_concat (arena_t \*arena, string \*dest, const string \*src)

  Concatenates `src` to `dest`.

- u64 string_concatb (arena_t \*arena, string \*dest, const string \*src, const u64 len)

  Concatenates `len` bytes of `src` to `dest`.

- u64 string_concatf (arena_t \*arena, string \*dest, const cstr \*fmt,...)

  Concatenates a formatted cstr to a string.

- b32 stringcmp (const string \*first, const string \*second)

  Compares two string for equality.

- b32 stringcmpb (const string \*first, const string \*second, const u64 len)

  Compares `len` bytes of each string.

- i32 stringcmpl (const string \*first, const string \*second)

  Compares two string lexicographically.

- u64 string_split (string \*src, u8 delim, string \*\*\*darray, arena_t \*arena)

  Splits a string by a delimiter.

- void string_trim (string \*str)

  Trims whitespace from the start and end of a string.

- void string_trim_left (string \*str)

  Trims whitespace from the start of a string.

- void string_trim_right (string \*str)

  Trims whitespace from the end of a string.

- i64 string_findc (string \*haystack, u8 needle)

  Finds the first occurrence of a byte in a string.

- i64 string_find_sstr (string \*haystack, string \*needle)

  Finds the first occurrence of a string in another string.

- u64 string_replace (arena_t \*arena, string \*str, const string \*from, const string \*to)

  Replaces every occurrence of `from` in `str` with `to`.

- string \* string_join (arena_t \*arena, string \*\*parts, const string \*sep)

  Joins a dynamic array of string with a separator.

- void string_to_lower (string \*str)

  Converts the ASCII letters of a string to lower case.

- void string_to_upper (string \*str)

  Converts the ASCII letters of a string to upper case.

## Detailed Description

Arena-owned strings with slicing and manipulation helpers.

## Macro Definition Documentation

### HTILS_STR

HTILS_STR

string.h

string.h

HTILS_STR

`#define HTILS_STR( base)`

<div data-wrapper="1" role="strong">

Value:

</div>

    string_from_cstr(arena, base)

### print_string

print_string

string.h

string.h

print_string

`#define print_string ".*s"`

Helper macro for printing strings.

### print_string_arg

print_string_arg

string.h

string.h

print_string_arg

`#define print_string_arg( string)`

<div data-wrapper="1" role="strong">

Value:

</div>

    (int)(string)->len, (cstr *)(string)->base

Helper macro that works with print_string.

## Typedef Documentation

### string

string

string.h

string.h

string

`typedef struct _string string`

A string.

### string_slice

string_slice

string.h

string.h

string_slice

`typedef string string_slice`

A non-owning view of a string.

Shares string's layout (a `base` and `len`) but is not owned by an arena; use it to pass string contents around without allocating.

## Function Documentation

### string_concat()

string_concat

string.h

string.h

string_concat

`u64 string_concat (arena_t * arena, string * dest, const string * src)`

Concatenates `src` to `dest`.

Allocates a buffer for the whole of `dest` plus `src`, copies both in, and updates `dest` in place to point at it. The previous buffer is left to the arena.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena`, `dest`, and `src` must be valid and cannot be `null`.

- `dest` and `src` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                            |
|-------|--------------------------------------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| src   | The string to concatenate to `dest`.       |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The length of the new string for verification purposes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string, arena, arena_alloc()

</div>

### string_concatb()

string_concatb

string.h

string.h

string_concatb

`u64 string_concatb (arena_t * arena, string * dest, const string * src, const u64 len)`

Concatenates `len` bytes of `src` to `dest`.

Like string_concat(), but appends only the first `len` bytes of `src`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena`, `dest`, and `src` must be valid and cannot be `null`.

- `dest` and `src` must not be empty.

- `len` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                            |
|-------|--------------------------------------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| src   | The string to concatenate to `dest`.       |
| len   | The number of bytes to concatenate.        |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The length of the new string for verification purposes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string, arena, arena_alloc()

</div>

### string_concatf()

string_concatf

string.h

string.h

string_concatf

`u64 string_concatf (arena_t * arena, string * dest, const cstr * fmt, ...)`

Concatenates a formatted cstr to a string.

Formats `fmt` with the variadic arguments using vsnprintf(), then appends the result to `dest`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena`, `dest`, and `fmt` must be valid and cannot be `null`.

- `dest` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                            |
|-------|--------------------------------------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| fmt   | The format cstr to append to `dest`.       |
| ...   | The variadic arguments for `fmt`.          |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The length of the new string for verification purposes.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string, arena, arena_alloc()

</div>

### string_dup()

string_dup

string.h

string.h

string_dup

`string * string_dup (arena_t * arena, const string * from)`

Duplicates `from` to a new string.

Allocates a new string with string_new(), and copies the contents to it.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `from` must be valid and cannot be `null`.

- `from` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| arena | The arena to allocate from. |
| from  | The string to duplicate.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the new string.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_new()

</div>

### string_dup_to_cstr()

string_dup_to_cstr

string.h

string.h

string_dup_to_cstr

`cstr * string_dup_to_cstr (arena_t * arena, const string * from)`

Copies a string into a null-terminated cstr in `arena`.

Allocates `from->len` plus one byte in `arena`, copies the contents into it, and writes `'\0'` after the last byte. The source is never written, so a string_slice in the middle of a parent string stays intact.

> [!NOTE]
> The buffer is arena-owned and is never freed individually. Prefer it over string_to_cstr() whenever the string may be a string_slice.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `from` must be valid and cannot be `null`.

- `from` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| arena | The arena to allocate from. |
| from  | The string to copy.         |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the null-terminated copy.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_to_cstr(), string_dup()

</div>

### string_find_sstr()

string_find_sstr

string.h

string.h

string_find_sstr

`i64 string_find_sstr (string * haystack, string * needle)`

Finds the first occurrence of a string in another string.

Scans `haystack` for the whole of `needle`, and returns -1 when `needle` is longer than `haystack`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `haystack` and `needle` must be valid and cannot be `null`.

- `haystack` and `needle` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                           |
|----------|---------------------------|
| haystack | The string to search in.  |
| needle   | The string to search for. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The index of the first occurrence of `needle`, or -1 if it is not found.

</div>

### string_findc()

string_findc

string.h

string.h

string_findc

`i64 string_findc (string * haystack, u8 needle)`

Finds the first occurrence of a byte in a string.

Scans `haystack` from the start for `needle`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `haystack` must be valid and cannot be `null`.

- `haystack` must not be empty.

- `needle` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                          |
|----------|--------------------------|
| haystack | The string to search in. |
| needle   | The byte to search for.  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The index of the first occurrence of `needle`, or -1 if it is not found.

</div>

### string_from_cstr()

string_from_cstr

string.h

string.h

string_from_cstr

`string * string_from_cstr (arena_t * arena, const cstr * base)`

Creates a string from a C-string.

Copies `base` into a new string, measuring it with strlen().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `base` must be valid and cannot be `null`.

- `base` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                         |
|-------|-----------------------------------------|
| arena | The arena to allocate from.             |
| base  | The C-string to create the string from. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the new string.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_new(), strlen().

</div>

### string_join()

string_join

string.h

string.h

string_join

`string * string_join (arena_t * arena, string ** parts, const string * sep)`

Joins a dynamic array of string with a separator.

Measures `parts` and `sep` once, allocates the result with string_new(), then copies each part with `sep` in between.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `parts` and `sep` must be valid and cannot be `null`.

- `parts` must have at least one element, and every element and `sep` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                                          |
|-------|----------------------------------------------------------|
| arena | The arena to allocate the new string from.               |
| parts | The string pointers to join, as built by string_split(). |
| sep   | The separator between parts.                             |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The joined string.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_split(), string_concat()

</div>

### string_new()

string_new

string.h

string.h

string_new

`string * string_new (arena_t * arena, const u64 len)`

Creates a new string.

Allocates a string header and its backing buffer with arena_alloc(). The contents are left uninitialized.

> [!NOTE]
> Reserves one spare byte at `base`\[len\] for string_to_cstr().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `len` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| arena | The arena to allocate from. |
| len   | The length for the string.  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the new string.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc()

</div>

### string_replace()

string_replace

string.h

string.h

string_replace

`u64 string_replace (arena_t * arena, string * str, const string * from, const string * to)`

Replaces every occurrence of `from` in `str` with `to`.

Counts the matches, allocates the final buffer once, and copies the untouched spans and `to` into it. `str` is repointed at the new buffer, so `from` may alias `str's` old buffer.

> [!NOTE]
> A string cannot be empty, so `to` cannot be used to delete text.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `str` must be valid and cannot be `null`.

- `str`, `from`, and `to` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                            |
|-------|--------------------------------------------|
| arena | The arena to allocate the new buffer from. |
| str   | The string to rewrite in place.            |
| from  | The string to look for.                    |
| to    | The string to put in its place.            |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The new length of `str`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_concat(), string_find_sstr()

</div>

### string_slice_from_cstr()

string_slice_from_cstr

string.h

string.h

string_slice_from_cstr

`string_slice string_slice_from_cstr (u8 * base, u64 len)`

Creates a string_slice from a C-string.

Wraps `base` and `len` as a value instead of a pointer, so no arena allocation is needed.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `base` must be valid and cannot be `null`.

- `len` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                               |
|------|-----------------------------------------------|
| base | The C-string to create the string_slice from. |
| len  | The length of the C-string.                   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string_slice.

</div>

### string_slice_from_string()

string_slice_from_string

string.h

string.h

string_slice_from_string

`string_slice string_slice_from_string (string * str)`

Creates a string_slice from a string.

Wraps the `base` and `len` of `str` as a value instead of a pointer, so no arena allocation is needed.

<div class="formalpara">

<div class="title">

Precondition

</div>

`str` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                                             |
|-----|---------------------------------------------|
| str | The string to create the string_slice from. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A string_slice.

</div>

### string_split()

string_split

string.h

string.h

string_split

`u64 string_split (string * src, u8 delim, string *** darray, arena_t * arena)`

Splits a string by a delimiter.

Splits `src` on every `delim` byte and stores each piece in `darray` as a string. Runs of delimiters are skipped, so empty pieces are never stored.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `src`, `darray`, and `arena` must be valid and cannot be `null`.

- `src` must not be empty.

- `delim` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                                 |
|--------|-------------------------------------------------|
| src    | The string to split.                            |
| delim  | The delimiter to split by.                      |
| darray | The dynamic array to store the split string in. |
| arena  | The arena to allocate the dynamic array from.   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of string stored in `darray`.

</div>

### string_to_cstr()

string_to_cstr

string.h

string.h

string_to_cstr

`cstr * string_to_cstr (const string * str)`

Converts a string to a cstr.

Casts `str's` base and writes `'\0'` at `str->len` first.

> [!NOTE]
> Null-terminates in place, writing to the string's buffer. A string_slice must have a spare byte at `len` (a full string does). Use string_dup_to_cstr() when the string may be a slice.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                        |
|-----|------------------------|
| str | The string to convert. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the cstr.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string, cstr, string_dup_to_cstr()

</div>

### string_to_lower()

string_to_lower

string.h

string.h

string_to_lower

`void string_to_lower (string * str)`

Converts the ASCII letters of a string to lower case.

Changes only `A`-`Z`, in place. Bytes at or above 128 are left alone, and no locale is consulted.

<div class="formalpara">

<div class="title">

Precondition

</div>

`str` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                        |
|-----|------------------------|
| str | The string to convert. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_to_upper()

</div>

### string_to_upper()

string_to_upper

string.h

string.h

string_to_upper

`void string_to_upper (string * str)`

Converts the ASCII letters of a string to upper case.

Changes only `a`-`z`, in place. Bytes at or above 128 are left alone, and no locale is consulted.

<div class="formalpara">

<div class="title">

Precondition

</div>

`str` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                        |
|-----|------------------------|
| str | The string to convert. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string_to_lower()

</div>

### string_trim()

string_trim

string.h

string.h

string_trim

`void string_trim (string * str)`

Trims whitespace from the start and end of a string.

Moves `str's` base forward past leading whitespace, then shortens `len` past trailing whitespace.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                     |
|-----|---------------------|
| str | The string to trim. |

</div>

### string_trim_left()

string_trim_left

string.h

string.h

string_trim_left

`void string_trim_left (string * str)`

Trims whitespace from the start of a string.

Moves `str's` base forward past leading whitespace and shortens `len` by the same amount.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                     |
|-----|---------------------|
| str | The string to trim. |

</div>

### string_trim_right()

string_trim_right

string.h

string.h

string_trim_right

`void string_trim_right (string * str)`

Trims whitespace from the end of a string.

Shortens `str's` len past trailing whitespace.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                     |
|-----|---------------------|
| str | The string to trim. |

</div>

### stringcmp()

stringcmp

string.h

string.h

stringcmp

`b32 stringcmp (const string * first, const string * second)`

Compares two string for equality.

Compares their lengths and bases with memcmp().

<div class="formalpara">

<div class="title">

Precondition

</div>

- `first` and `second` must be valid and cannot be `null`.

- `first` and `second` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                               |
|--------|-------------------------------|
| first  | The first string to compare.  |
| second | The second string to compare. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if equal, false if not.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

string, memcmp()

</div>

### stringcmpb()

stringcmpb

string.h

string.h

stringcmpb

`b32 stringcmpb (const string * first, const string * second, const u64 len)`

Compares `len` bytes of each string.

Compares the first `len` bytes of `first` and `second` to check if they are equal.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `first` and `second` must be valid and cannot be `null`.

- `first` and `second` must not be empty.

- `len` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                 |
|--------|---------------------------------|
| first  | The first string to compare.    |
| second | The second string to compare.   |
| len    | The number of bytes to compare. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the bytes are equal, false if they are not.

</div>

### stringcmpl()

stringcmpl

string.h

string.h

stringcmpl

`i32 stringcmpl (const string * first, const string * second)`

Compares two string lexicographically.

Compares byte by byte over the shorter length with memcmp(), then falls back to the lengths, so a prefix sorts before the longer string.

> [!NOTE]
> Unlike stringcmp(), this orders strings rather than testing equality, and it accepts empty strings.

<div class="formalpara">

<div class="title">

Precondition

</div>

`first` and `second` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                               |
|--------|-------------------------------|
| first  | The first string to compare.  |
| second | The second string to compare. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A negative value when `first` sorts before `second`, zero when they are equal, and a positive value otherwise.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

stringcmp()

</div>
