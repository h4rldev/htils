# include/htils/string.h File Reference

Arena-owned strings with slicing and manipulation helpers.

    #include <string.h>
    #include <htils/arena.h>
    #include <htils/basictypes.h>

## Data Structures

- struct \_string

  A string.

## Macros

- \#define print_string   ".\*s"

- \#define print_string_arg(string)

- \#define HTILS_STR(base)

  Creates a string from a C-string using the local `arena`.

- \#define HTILS_STR_SLICE(base)

  Creates a string_slice from a C-string.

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

`#define HTILS_STR( base)`

**Value:**

    string_from_cstr(arena, base)

Creates a string from a C-string using the local `arena`.

Expands to `string_from_cstr(arena, base)`, so a variable named `arena` of type arena_t must be in scope at the expansion point.

``` c
arena_t *arena = arena_new(MiB(1), KiB(64));
string *greeting = HTILS_STR("hello");

printf("%" print_string "\n", print_string_arg(greeting));
arena_free(arena);
```

**Precondition**

`base` must be valid and cannot be `null`, and must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| base | The C-string literal or `cstr` to convert. |

**Returns**

A pointer to the new string.

**See also**

string_from_cstr()

### HTILS_STR_SLICE

`#define HTILS_STR_SLICE( base)`

**Value:**

    string_slice_from_cstr((u8 *)(base), (u64)strlen(base))

Creates a string_slice from a C-string.

Measures `base` with strlen() and wraps it as a value with string_slice_from_cstr(). No arena allocation is needed.

> [!NOTE]
> `base` is evaluated twice, once for the pointer and once by `strlen()`. Do not pass an expression with side effects.

``` c
string_slice greeting = HTILS_STR_SLICE("hello");

printf("%.*s\n", (int)greeting.len, (cstr *)greeting.base);
```

**Precondition**

`base` must be valid and cannot be `null`, and must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| base | The C-string literal or `cstr` to view. |

**Returns**

A string_slice over `base`.

**See also**

string_slice_from_cstr(), HTILS_STR()

### print_string

`#define print_string ".*s"`

Helper macro for printing strings.

### print_string_arg

`#define print_string_arg( string)`

**Value:**

    (int)(string)->len, (cstr *)(string)->base

Helper macro that works with print_string.

## Typedef Documentation

### string

`typedef struct _string string`

A string.

### string_slice

`typedef string string_slice`

A non-owning view of a string.

Shares string's layout (a `base` and `len`) but is not owned by an arena; use it to pass string contents around without allocating.

## Function Documentation

### string_concat()

`u64 string_concat (arena_t * arena, string * dest, const string * src)`

Concatenates `src` to `dest`.

Allocates a buffer for the whole of `dest` plus `src`, copies both in, and updates `dest` in place to point at it. The previous buffer is left to the arena.

**Precondition**

- `arena`, `dest`, and `src` must be valid and cannot be `null`.

- `dest` and `src` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| src   | The string to concatenate to `dest`.       |

**Returns**

The length of the new string for verification purposes.

**See also**

string, arena, arena_alloc()

### string_concatb()

`u64 string_concatb (arena_t * arena, string * dest, const string * src, const u64 len)`

Concatenates `len` bytes of `src` to `dest`.

Like string_concat(), but appends only the first `len` bytes of `src`.

``` c
string *dest = string_from_cstr(arena, "hello");
string *src = string_from_cstr(arena, "world");

string_concatb(arena, dest, src, 3);
// dest is "hellowor"
```

**Precondition**

- `arena`, `dest`, and `src` must be valid and cannot be `null`.

- `dest` and `src` must not be empty.

- `len` must be greater than 0 and no greater than `src->len`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| src   | The string to concatenate to `dest`.       |
| len   | The number of bytes to concatenate.        |

**Returns**

The length of the new string for verification purposes.

**See also**

string, arena, arena_alloc()

### string_concatf()

`u64 string_concatf (arena_t * arena, string * dest, const cstr * fmt, ...)`

Concatenates a formatted cstr to a string.

Formats `fmt` with the variadic arguments using vsnprintf(), then appends the result to `dest`.

**Precondition**

- `arena`, `dest`, and `fmt` must be valid and cannot be `null`.

- `dest` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the new string from. |
| dest  | The string to append to.                   |
| fmt   | The format cstr to append to `dest`.       |
| ...   | The variadic arguments for `fmt`.          |

**Returns**

The length of the new string for verification purposes.

**See also**

string, arena, arena_alloc()

### string_dup()

`string * string_dup (arena_t * arena, const string * from)`

Duplicates `from` to a new string.

Allocates a new string with string_new(), and copies the contents to it.

**Precondition**

- `arena` and `from` must be valid and cannot be `null`.

- `from` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from. |
| from  | The string to duplicate.    |

**Returns**

A pointer to the new string.

**See also**

string_new()

### string_dup_to_cstr()

`cstr * string_dup_to_cstr (arena_t * arena, const string * from)`

Copies a string into a null-terminated cstr in `arena`.

Allocates `from->len` plus one byte in `arena`, copies the contents into it, and writes `'\0'` after the last byte. The source is never written, so a string_slice in the middle of a parent string stays intact.

> [!NOTE]
> The buffer is arena-owned and is never freed individually. Prefer it over string_to_cstr() whenever the string may be a string_slice.

**Precondition**

- `arena` and `from` must be valid and cannot be `null`.

- `from` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from. |
| from  | The string to copy.         |

**Returns**

A pointer to the null-terminated copy.

**See also**

string_to_cstr(), string_dup()

### string_find_sstr()

`i64 string_find_sstr (string * haystack, string * needle)`

Finds the first occurrence of a string in another string.

Scans `haystack` for the whole of `needle`, and returns -1 when `needle` is longer than `haystack`.

**Precondition**

- `haystack` and `needle` must be valid and cannot be `null`.

- `haystack` and `needle` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| haystack | The string to search in.  |
| needle   | The string to search for. |

**Returns**

The index of the first occurrence of `needle`, or -1 if it is not found.

### string_findc()

`i64 string_findc (string * haystack, u8 needle)`

Finds the first occurrence of a byte in a string.

Scans `haystack` from the start for `needle`.

**Precondition**

- `haystack` must be valid and cannot be `null`.

- `haystack` must not be empty.

- `needle` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| haystack | The string to search in. |
| needle   | The byte to search for.  |

**Returns**

The index of the first occurrence of `needle`, or -1 if it is not found.

### string_from_cstr()

`string * string_from_cstr (arena_t * arena, const cstr * base)`

Creates a string from a C-string.

Copies `base` into a new string, measuring it with strlen().

``` c
arena_t *arena = arena_new(GiB(1), MiB(1));
string *greeting = string_from_cstr(arena, "hello");
string_concat(arena, greeting, string_from_cstr(arena, " world"));
printf("%" print_string "\n", print_string_arg(greeting));
arena_free(arena);
```

**Precondition**

- `arena` and `base` must be valid and cannot be `null`.

- `base` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.             |
| base  | The C-string to create the string from. |

**Returns**

A pointer to the new string.

**See also**

string_new(), strlen().

### string_join()

`string * string_join (arena_t * arena, string ** parts, const string * sep)`

Joins a dynamic array of string with a separator.

Measures `parts` and `sep` once, allocates the result with string_new(), then copies each part with `sep` in between.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `parts` and `sep` must be valid and cannot be `null`.

- `parts` must have at least one element, and every element and `sep` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the new string from.               |
| parts | The string pointers to join, as built by string_split(). |
| sep   | The separator between parts.                             |

**Returns**

The joined string.

**See also**

string_split(), string_concat()

### string_new()

`string * string_new (arena_t * arena, const u64 len)`

Creates a new string.

Allocates a string header and its backing buffer with arena_alloc(). The contents are left uninitialized.

> [!NOTE]
> Reserves one spare byte at `base`\[len\] for string_to_cstr().

**Precondition**

- `arena` must be valid and cannot be `null`.

- `len` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from. |
| len   | The length for the string.  |

**Returns**

A pointer to the new string.

**See also**

arena_alloc()

### string_replace()

`u64 string_replace (arena_t * arena, string * str, const string * from, const string * to)`

Replaces every occurrence of `from` in `str` with `to`.

Counts the matches, allocates the final buffer once, and copies the untouched spans and `to` into it. `str` is repointed at the new buffer, so `from` may alias `str's` old buffer.

> [!NOTE]
> A string cannot be empty, so `to` cannot be used to delete text.

**Precondition**

- `arena` and `str` must be valid and cannot be `null`.

- `str`, `from`, and `to` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the new buffer from. |
| str   | The string to rewrite in place.            |
| from  | The string to look for.                    |
| to    | The string to put in its place.            |

**Returns**

The new length of `str`.

**See also**

string_concat(), string_find_sstr()

### string_slice_from_cstr()

`string_slice string_slice_from_cstr (u8 * base, u64 len)`

Creates a string_slice from a C-string.

Wraps `base` and `len` as a value instead of a pointer, so no arena allocation is needed.

**Precondition**

- `base` must be valid and cannot be `null`.

- `len` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| base | The C-string to create the string_slice from. |
| len  | The length of the C-string.                   |

**Returns**

A string_slice.

### string_slice_from_string()

`string_slice string_slice_from_string (string * str)`

Creates a string_slice from a string.

Wraps the `base` and `len` of `str` as a value instead of a pointer, so no arena allocation is needed.

**Precondition**

`str` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to create the string_slice from. |

**Returns**

A string_slice.

### string_split()

`u64 string_split (string * src, u8 delim, string *** darray, arena_t * arena)`

Splits a string by a delimiter.

Splits `src` on every `delim` byte and appends each non-empty piece to `*darray` as a new string allocated from `arena`. Runs of delimiters are skipped, so empty pieces are never stored; existing elements of `*darray` are kept.

``` c
string **parts = {0};
da_new(arena, parts, 4);

string *line = string_from_cstr(arena, "one,two,,three");
u64 count = string_split(line, ',', &parts, arena);
// count == 3, da_len(parts) == 3, parts[2] is "three"
```

**Precondition**

- `src`, `darray`, and `arena` must be valid and cannot be `null`.

- `*darray` must be non-null and initialized with da_new().

- `src` must not be empty.

- `delim` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| src | The string to split. |
| delim | The delimiter to split by. |
| darray | Pointer to the initialized dynamic array to append the split string to. |
| arena | The arena to allocate the split pieces and array growth from. |

**Returns**

The number of new string elements appended to `*darray`, not the array's total length.

**See also**

da_new(), da_append(), string_join()

### string_to_cstr()

`cstr * string_to_cstr (const string * str)`

Converts a string to a cstr.

Casts `str's` base and writes `'\0'` at `str->len` first.

> [!NOTE]
> Null-terminates in place, writing to the string's buffer. A string_slice must have a spare byte at `len` (a full string does). Use string_dup_to_cstr() when the string may be a slice.

**Precondition**

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to convert. |

**Returns**

A pointer to the cstr.

**See also**

string, cstr, string_dup_to_cstr()

### string_to_lower()

`void string_to_lower (string * str)`

Converts the ASCII letters of a string to lower case.

Changes only `A`-`Z`, in place. Bytes at or above 128 are left alone, and no locale is consulted.

**Precondition**

`str` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to convert. |

**See also**

string_to_upper()

### string_to_upper()

`void string_to_upper (string * str)`

Converts the ASCII letters of a string to upper case.

Changes only `a`-`z`, in place. Bytes at or above 128 are left alone, and no locale is consulted.

**Precondition**

`str` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to convert. |

**See also**

string_to_lower()

### string_trim()

`void string_trim (string * str)`

Trims whitespace from the start and end of a string.

Moves `str's` base forward past leading whitespace, then shortens `len` past trailing whitespace.

> [!NOTE]
> If `str` is all whitespace, `len` becomes 0 and `base` points one past the original end.

``` c
string *s = string_from_cstr(arena, "  hi ");
string_trim(s);
// s is "hi", len == 2
```

**Precondition**

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to trim. |

### string_trim_left()

`void string_trim_left (string * str)`

Trims whitespace from the start of a string.

Moves `str's` base forward past leading whitespace and shortens `len` by the same amount.

> [!NOTE]
> If `str` is all whitespace, `len` becomes 0 and `base` points one past the original end.

**Precondition**

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to trim. |

### string_trim_right()

`void string_trim_right (string * str)`

Trims whitespace from the end of a string.

Shortens `str's` len past trailing whitespace.

> [!NOTE]
> If `str` is all whitespace, `len` becomes 0; `base` is unchanged.

**Precondition**

- `str` must be valid and cannot be `null`.

- `str` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| str | The string to trim. |

### stringcmp()

`b32 stringcmp (const string * first, const string * second)`

Compares two string for equality.

Compares their lengths and bases with memcmp().

**Precondition**

- `first` and `second` must be valid and cannot be `null`.

- `first` and `second` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| first  | The first string to compare.  |
| second | The second string to compare. |

**Returns**

True if equal, false if not.

**See also**

string, memcmp()

### stringcmpb()

`b32 stringcmpb (const string * first, const string * second, const u64 len)`

Compares `len` bytes of each string.

Compares the first `len` bytes of `first` and `second` to check if they are equal.

``` c
string *a = string_from_cstr(arena, "hello");
string *b = string_from_cstr(arena, "help");

stringcmpb(a, b, 3); // true, "hel" vs "hel"
stringcmpb(a, b, 4); // false, "hell" vs "help"
```

**Precondition**

- `first` and `second` must be valid and cannot be `null`.

- `first` and `second` must not be empty.

- `len` must be greater than 0 and no greater than the shorter of `first->len` and `second->len`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| first  | The first string to compare.    |
| second | The second string to compare.   |
| len    | The number of bytes to compare. |

**Returns**

True if the bytes are equal, false if they are not.

**See also**

stringcmp(), stringcmpl()

### stringcmpl()

`i32 stringcmpl (const string * first, const string * second)`

Compares two string lexicographically.

Compares byte by byte over the shorter length with memcmp(), then falls back to the lengths, so a prefix sorts before the longer string.

> [!NOTE]
> Unlike stringcmp(), this orders strings rather than testing equality, and it accepts empty strings.

**Precondition**

`first` and `second` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| first  | The first string to compare.  |
| second | The second string to compare. |

**Returns**

A negative value when `first` sorts before `second`, zero when they are equal, and a positive value otherwise.

**See also**

stringcmp()

