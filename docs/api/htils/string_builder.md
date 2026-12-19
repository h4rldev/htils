# include/htils/string_builder.h File Reference

include/htils/string_builder.h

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

string_builder_t

string_builder.h

string_builder.h

string_builder_t

`typedef struct string_builder string_builder_t`

A growable buffer for building a string out of parts.

Keeps the current contents in `str` and the number of bytes its buffer can hold in `cap`. Appends write in place while the capacity lasts, and the buffer doubles when it does not, so a sequence of appends costs one copy per growth instead of one copy per append.

The buffer belongs to the arena and is never freed, and a growth abandons the old buffer rather than moving it.

> [!NOTE]
> `str` is a valid string at every point, with `str->len` holding the bytes appended so far; pass it to anything that takes a string.

## Function Documentation

### sb_append()

sb_append

string_builder.h

string_builder.h

sb_append

`u64 sb_append (string_builder_t * builder, const string * src)`

Appends a string to the builder.

Copies `src` after the current contents, growing the buffer first when the remaining capacity is too small. Appending the builder's own `str` duplicates the current contents.

<div class="formalpara">

<div class="title">

Precondition

</div>

`builder` and `src` must be valid and cannot be `null`; `src` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                           |
|---------|---------------------------|
| builder | The builder to append to. |
| src     | The string to append.     |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The new length of `builder->str`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sb_new(), string_concat().

</div>

### sb_append_cstr()

sb_append_cstr

string_builder.h

string_builder.h

sb_append_cstr

`u64 sb_append_cstr (string_builder_t * builder, const cstr * src)`

Appends a NUL-terminated string to the builder.

Delegates to sb_append() with a view over `src`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`builder` and `src` must be valid and cannot be `null`; `src` must also be non-empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                           |
|---------|---------------------------|
| builder | The builder to append to. |
| src     | The C string to append.   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The new length of `builder->str`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sb_append(), sb_appendf().

</div>

### sb_appendf()

sb_appendf

string_builder.h

string_builder.h

sb_appendf

`u64 sb_appendf (string_builder_t * builder, const cstr * fmt, ...)`

Appends formatted output to the builder.

Measures the result with `vsnprintf(NULL, 0, ...)`, grows once when needed, then writes it directly at the end of the buffer, so the format is evaluated twice but never copied.

> [!NOTE]
> An empty result, such as `"s"` with `""`, writes nothing and leaves the length unchanged.

<div class="formalpara">

<div class="title">

Precondition

</div>

`builder` and `fmt` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                                   |
|---------|-----------------------------------|
| builder | The builder to append to.         |
| fmt     | The `printf` style format string. |
| ...     | The arguments for `fmt`.          |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The new length of `builder->str`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sb_append(), string_concatf().

</div>

### sb_new()

sb_new

string_builder.h

string_builder.h

sb_new

`string_builder_t * sb_new (arena_t * arena, u64 cap)`

Creates a new string builder.

Allocates the builder and a first buffer of `cap` content bytes. The growth policy doubles the capacity from there, so `cap` should be a reasonable guess at the final size rather than `1`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`, and `cap` must be greater than `0`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                        |
|-------|----------------------------------------|
| arena | The arena to allocate from.            |
| cap   | The initial capacity in content bytes. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A new string_builder_t with an empty non-`null` `str`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sb_append(), sb_append_cstr(), sb_appendf().

</div>
