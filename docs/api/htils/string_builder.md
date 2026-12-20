# include/htils/string_builder.h File Reference

Amortized string building from parts.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Data Structures

- struct string_builder

  A growable buffer for building a string out of parts.

## Typedefs

- typedef struct string_builder string_builder_t

  A growable buffer for building a string out of parts.

## Functions

- string_builder_t \* sb_new (arena_t \*arena, u64 cap)

  Creates a new string builder.

- u64 sb_append (string_builder_t \*builder, const string \*src)

  Appends a string to the builder.

- u64 sb_append_cstr (string_builder_t \*builder, const cstr \*src)

  Appends a NUL-terminated string to the builder.

- u64 sb_appendf (string_builder_t \*builder, const cstr \*fmt,...)

  Appends formatted output to the builder.

## Detailed Description

Amortized string building from parts.

## Typedef Documentation

### string_builder_t

`typedef struct string_builder string_builder_t`

A growable buffer for building a string out of parts.

Keeps the current contents in `str` and the number of bytes its buffer can hold in `cap`. Appends write in place while the capacity lasts, and the buffer doubles when it does not, so a sequence of appends costs one copy per growth instead of one copy per append.

The buffer belongs to the arena and is never freed, and a growth abandons the old buffer rather than moving it.

> [!NOTE]
> `str` is a valid string at every point, with `str->len` holding the bytes appended so far. It is empty after sb_new() and until the first append, and many functions that take a string assert non-empty input, so check `str->len` before passing it to them.

## Function Documentation

### sb_append()

`u64 sb_append (string_builder_t * builder, const string * src)`

Appends a string to the builder.

Copies `src` after the current contents, growing the buffer first when the remaining capacity is too small. Appending the builder's own `str` duplicates the current contents.

**Precondition**

`builder` and `src` must be valid and cannot be `null`; `src` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to. |
| src     | The string to append.     |

**Returns**

The new length of `builder->str`.

**See also**

sb_new(), string_concat().

### sb_append_cstr()

`u64 sb_append_cstr (string_builder_t * builder, const cstr * src)`

Appends a NUL-terminated string to the builder.

Measures `src` with `strlen()`, grows the buffer when the current contents plus the new length do not fit, and copies `src` directly after the current contents.

**Precondition**

`builder` and `src` must be valid and cannot be `null`; `src` must also be non-empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to. |
| src     | The C string to append.   |

**Returns**

The new length of `builder->str`.

**See also**

sb_append(), sb_appendf().

### sb_appendf()

`u64 sb_appendf (string_builder_t * builder, const cstr * fmt, ...)`

Appends formatted output to the builder.

Measures the result with `vsnprintf(NULL, 0, ...)`, grows once when needed, then writes it directly at the end of the buffer, so the format is evaluated twice but never copied.

> [!NOTE]
> An empty result, such as `"s"` with `""`, writes nothing and leaves the length unchanged.

**Precondition**

`builder` and `fmt` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to.         |
| fmt     | The `printf` style format string. |
| ...     | The arguments for `fmt`.          |

**Returns**

The new length of `builder->str`.

**See also**

sb_append(), string_concatf().

### sb_new()

`string_builder_t * sb_new (arena_t * arena, u64 cap)`

Creates a new string builder.

Allocates the builder and a first buffer of `cap` content bytes. The growth policy doubles the capacity from there, so `cap` should be a reasonable guess at the final size rather than `1`.

**Precondition**

`arena` must be valid and cannot be `null`, and `cap` must be greater than `0`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.            |
| cap   | The initial capacity in content bytes. |

**Returns**

A new string_builder_t with an empty non-`null` `str`.

**See also**

sb_append(), sb_append_cstr(), sb_appendf().

