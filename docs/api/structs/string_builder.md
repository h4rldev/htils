# string_builder Struct Reference

A growable buffer for building a string out of parts.

`#include <string_builder.h>`

## Data Fields

- arena_t \* arena

- string \* str

- u64 cap

## Detailed Description

A growable buffer for building a string out of parts.

Keeps the current contents in `str` and the number of bytes its buffer can hold in `cap`. Appends write in place while the capacity lasts, and the buffer doubles when it does not, so a sequence of appends costs one copy per growth instead of one copy per append.

The buffer belongs to the arena and is never freed, and a growth abandons the old buffer rather than moving it.

> [!NOTE]
> `str` is a valid string at every point, with `str->len` holding the bytes appended so far. It is empty after sb_new() and until the first append, and many functions that take a string assert non-empty input, so check `str->len` before passing it to them.

## Field Documentation

### arena

`arena_t* string_builder::arena`

The arena the builder allocates from.

### cap

`u64 string_builder::cap`

The number of content bytes `str->base` can hold.

### str

`string* string_builder::str`

The string built so far.

The documentation for this struct was generated from the following file:

include/htils/string_builder.h
