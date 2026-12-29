# xml_error Struct Reference

Details for a failed xml_parse().

`#include <xml.h>`

## Data Fields

- const cstr \* message

- u64 offset

- u32 line

- u32 column

## Detailed Description

Details for a failed xml_parse().

On success these fields are cleared to `null` and `0`. On failure `message` is a static ASCII string, linear in `offset` and `line` and column computation is done only after the parse fails.

> [!NOTE]
> `offset` is a byte offset in the original input, including any byte order mark. `line` and `column` are 1-based positions in the decoded text, with CRLF and lone CR treated as single line breaks; column counts bytes.

## Field Documentation

### column

`u32 xml_error::column`

1-based byte column in the decoded text.

### line

`u32 xml_error::line`

1-based line in the decoded text.

### message

`const cstr* xml_error::message`

Static ASCII error message, or `null` on success.

### offset

`u64 xml_error::offset`

Byte offset in the original input of the failure.

The documentation for this struct was generated from the following file:

include/htils/xml.h
