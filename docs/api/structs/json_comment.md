# json_comment Struct Reference

One parsed JSONC comment.

`#include <json.h>`

## Data Fields

- json_comment_kind_t kind

- string text

## Detailed Description

One parsed JSONC comment.

`text` holds the bytes between the delimiters, with no trailing newline for line comments.

## Field Documentation

### kind

`json_comment_kind_t json_comment::kind`

The comment syntax.

### text

`string json_comment::text`

Comment body without its delimiters.

The documentation for this struct was generated from the following file:

include/htils/json.h
