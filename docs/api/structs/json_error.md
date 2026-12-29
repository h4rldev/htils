# json_error Struct Reference

Details for a failed json_parse().

`#include <json.h>`

## Data Fields

- const cstr \* message

- u64 offset

- u32 line

- u32 column

## Detailed Description

Details for a failed json_parse().

The message points at static ASCII text and never allocates. `offset`, `line`, and `column` locate the failing byte in the input; `line` and `column` are 1-based and `column` counts bytes since the last newline. On success `message` is `null` and the numeric fields are `0`.

## Field Documentation

### column

`u32 json_error::column`

One-based byte column of the failure, or `0`.

### line

`u32 json_error::line`

One-based line of the failure, or `0`.

### message

`const cstr* json_error::message`

Static ASCII reason, or `null` on success.

### offset

`u64 json_error::offset`

Byte offset of the failure in the input.

The documentation for this struct was generated from the following file:

include/htils/json.h
