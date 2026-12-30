# kdl_write_options Struct Reference

Options for kdl_writer_init().

`#include <kdl.h>`

## Data Fields

- u32 indent

- b32 quote_all_names

- b32 ascii_only

- b32 trailing_newline

## Detailed Description

Options for kdl_writer_init().

A zero-initialized struct writes canonical strict KDL v2 with four-space indentation, bare names where legal, minimal escaping, LF newlines, and no trailing newline. A null options pointer behaves like a zero struct.

## Field Documentation

### ascii_only

`b32 kdl_write_options::ascii_only`

Escape non-ASCII characters in strings.

### indent

`u32 kdl_write_options::indent`

Spaces per nesting level; `0` uses four.

### quote_all_names

`b32 kdl_write_options::quote_all_names`

Quote every node and property name.

### trailing_newline

`b32 kdl_write_options::trailing_newline`

Append one newline after the last node.

The documentation for this struct was generated from the following file:

include/htils/kdl.h
