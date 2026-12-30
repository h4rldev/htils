# kdl_error Struct Reference

Details for a failed KDL operation.

`#include <kdl.h>`

## Data Fields

- const cstr \* message

- u64 offset

- u32 line

- u32 column

## Detailed Description

Details for a failed KDL operation.

On success these fields are cleared to `null` and `0`. On failure `message` points at static ASCII text and `offset`, `line`, and `column` locate the failing byte in the text being parsed. `line` and `column` are one-based and `column` counts bytes since the last newline. When a rewrite hook changes the source, locations refer to the rewritten text.

> [!NOTE]
> A null `message` means success. Passing a null error pointer to any KDL function ignores error details.

## Field Documentation

### column

`u32 kdl_error::column`

One-based byte column of the failure, or `0`.

### line

`u32 kdl_error::line`

One-based line of the failure, or `0`.

### message

`const cstr* kdl_error::message`

Static ASCII reason, or `null` on success.

### offset

`u64 kdl_error::offset`

Byte offset of the failure in the parsed text.

The documentation for this struct was generated from the following file:

include/htils/kdl.h
