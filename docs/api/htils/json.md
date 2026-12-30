# include/htils/json.h File Reference

JSON parsing and writing over arena-owned values.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <htils/string_builder.h>

## Data Structures

- struct json_array

  A parsed JSON array.

- struct json_object_entry

  One key/value pair in a JSON object.

- struct json_object

  A parsed JSON object.

- struct json_comment

  One parsed JSONC comment.

- struct json_comment_list

  An ordered list of comments.

- struct json_comments

  Comments attached to a json_value_t.

- struct json_value

  A JSON value with a tagged union payload.

- struct json_write_options

  Formatting options for json_write_opts().

- struct json_error

  Details for a failed json_parse().

## Typedefs

- typedef enum json_type json_type_t

  The kind of a json_value_t.

- typedef struct json_value json_value_t

- typedef struct json_object_entry json_object_entry_t

- typedef struct json_array json_array_t

  A parsed JSON array.

- typedef struct json_object json_object_t

  A parsed JSON object.

- typedef enum json_comment_kind json_comment_kind_t

  The syntax of a parsed JSONC comment.

- typedef struct json_comment json_comment_t

  One parsed JSONC comment.

- typedef struct json_comment_list json_comment_list_t

  An ordered list of comments.

- typedef struct json_comments json_comments_t

  Comments attached to a json_value_t.

- typedef enum json_indent_kind json_indent_kind_t

  The indentation unit used by pretty output.

- typedef enum json_newline_kind json_newline_kind_t

  The line ending used by pretty output.

- typedef enum json_colon_style json_colon_style_t

  The spacing after a key's colon in pretty output.

- typedef struct json_write_options json_write_options_t

  Formatting options for json_write_opts().

- typedef struct json_error json_error_t

  Details for a failed json_parse().

## Enumerations

- enum json_type { JSON_NULL , JSON_BOOL , JSON_INT , JSON_UINT , JSON_REAL , JSON_BIG , JSON_STRING , JSON_ARRAY , JSON_OBJECT }

  The kind of a json_value_t.

- enum json_comment_kind { JSON_COMMENT_LINE , JSON_COMMENT_BLOCK }

  The syntax of a parsed JSONC comment.

- enum json_indent_kind { JSON_INDENT_SPACES , JSON_INDENT_TABS }

  The indentation unit used by pretty output.

- enum json_newline_kind { JSON_NEWLINE_LF , JSON_NEWLINE_CRLF }

  The line ending used by pretty output.

- enum json_colon_style { JSON_COLON_SPACE , JSON_COLON_TIGHT }

  The spacing after a key's colon in pretty output.

## Functions

- json_value_t \* json_parse (arena_t \*arena, const string \*src, json_error_t \*err)

  Parses a JSON document into an arena-owned value tree.

- json_value_t \* json_parse_big (arena_t \*arena, const string \*src, json_error_t \*err)

  Parses strict JSON with exact big-number preservation.

- json_value_t \* json_parse_jsonc (arena_t \*arena, const string \*src, json_error_t \*err)

  Parses a JSONC document into an arena-owned value tree.

- json_value_t \* json_parse_jsonc_big (arena_t \*arena, const string \*src, json_error_t \*err)

  Parses JSONC with exact big-number preservation.

- b32 json_write (string_builder_t \*builder, const json_value_t \*value)

  Writes a value tree as compact JSON text into a builder.

- b32 json_write_jsonc (string_builder_t \*builder, const json_value_t \*value)

  Writes a value tree as compact JSONC text with comments.

- b32 json_write_opts (string_builder_t \*builder, const json_value_t \*value, const json_write_options_t \*options)

  Writes a value tree with explicit formatting options.

- const json_value_t \* json_object_get (const json_value_t \*object, const string \*key)

  Looks up an object entry by key.

- const json_value_t \* json_array_get (const json_value_t \*array, u64 index)

  Returns an array element by index.

## Detailed Description

JSON parsing and writing over arena-owned values.

## Typedef Documentation

### json_array_t

`typedef struct json_array json_array_t`

A parsed JSON array.

Elements are stored as pointers in input order, and the array is allocated in the parse arena with the rest of the result.

> [!NOTE]
> An empty array has a `null` `items` and a `len` of `0`.

### json_colon_style_t

`typedef enum json_colon_style json_colon_style_t`

The spacing after a key's colon in pretty output.

### json_comment_kind_t

`typedef enum json_comment_kind json_comment_kind_t`

The syntax of a parsed JSONC comment.

### json_comment_list_t

`typedef struct json_comment_list json_comment_list_t`

An ordered list of comments.

> [!NOTE]
> An empty list has a `null` `items` and a `len` of `0`.

### json_comment_t

`typedef struct json_comment json_comment_t`

One parsed JSONC comment.

`text` holds the bytes between the delimiters, with no trailing newline for line comments.

### json_comments_t

`typedef struct json_comments json_comments_t`

Comments attached to a json_value_t.

Allocated only for values that have at least one attached comment. `leading` holds comments before the value, `trailing` holds comments after it, and `inner` holds comments before a container's closing delimiter. In an object, comments before a key attach to that entry's value.

### json_error_t

`typedef struct json_error json_error_t`

Details for a failed json_parse().

The message points at static ASCII text and never allocates. `offset`, `line`, and `column` locate the failing byte in the input; `line` and `column` are 1-based and `column` counts bytes since the last newline. On success `message` is `null` and the numeric fields are `0`.

### json_indent_kind_t

`typedef enum json_indent_kind json_indent_kind_t`

The indentation unit used by pretty output.

### json_newline_kind_t

`typedef enum json_newline_kind json_newline_kind_t`

The line ending used by pretty output.

### json_object_entry_t

`typedef struct json_object_entry json_object_entry_t`

### json_object_t

`typedef struct json_object json_object_t`

A parsed JSON object.

Entries are stored in first-insertion order. A duplicate key replaces the earlier value in place and keeps the first key's position.

> [!NOTE]
> An empty object has a `null` `entries` and a `len` of `0`.

### json_type_t

`typedef enum json_type json_type_t`

The kind of a json_value_t.

### json_value_t

`typedef struct json_value json_value_t`

### json_write_options_t

`typedef struct json_write_options json_write_options_t`

Formatting options for json_write_opts().

A zero-initialized struct writes compact strict JSON, the same as json_write(). Set `pretty` to enable newlines and indentation, and `jsonc` to emit attached comments. When `pretty` is true, the zero values of the other fields select two-space indentation, LF line endings, `": "` key/value spacing, and no trailing newline.

> [!NOTE]
> `indent_kind`, `indent_width`, `newline`, and `colon_style` are ignored while `pretty` is false, except that `newline` selects the line ending for `trailing_newline`.

## Enumeration Type Documentation

### json_colon_style

`enum json_colon_style`

The spacing after a key's colon in pretty output.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_COLON_SPACE | Emit `": "` after a key.              |
| JSON_COLON_TIGHT | Emit `":"` with no space after a key. |

### json_comment_kind

`enum json_comment_kind`

The syntax of a parsed JSONC comment.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_COMMENT_LINE  | Line comment.  |
| JSON_COMMENT_BLOCK | Block comment. |

### json_indent_kind

`enum json_indent_kind`

The indentation unit used by pretty output.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_INDENT_SPACES | Indent with spaces.            |
| JSON_INDENT_TABS   | Indent with one tab per level. |

### json_newline_kind

`enum json_newline_kind`

The line ending used by pretty output.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_NEWLINE_LF   | Emit `\n`.   |
| JSON_NEWLINE_CRLF | Emit `\r\n`. |

### json_type

`enum json_type`

The kind of a json_value_t.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_NULL   | `null`.                                               |
| JSON_BOOL   | `true` or `false`.                                    |
| JSON_INT    | Signed 64-bit integer.                                |
| JSON_UINT   | Unsigned 64-bit integer, used above `INT64_MAX`.      |
| JSON_REAL   | Double precision number with a fraction or exponent.  |
| JSON_BIG    | Exact number token outside the default number ranges. |
| JSON_STRING | UTF-8 text.                                           |
| JSON_ARRAY  | Ordered sequence of values.                           |
| JSON_OBJECT | Ordered set of key/value pairs.                       |

## Function Documentation

### json_array_get()

`const json_value_t * json_array_get (const json_value_t * array, u64 index)`

Returns an array element by index.

**Precondition**

- `array` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| array | The value to look in.         |
| index | The zero-based element index. |

**Returns**

The element at `index`, or `null` when `array` is not an array or `index` is out of range.

**See also**

json_parse(), json_object_get().

### json_object_get()

`const json_value_t * json_object_get (const json_value_t * object, const string * key)`

Looks up an object entry by key.

The lookup is linear for small objects and uses a hash table once an object grows past a small threshold. The key is compared by exact bytes.

**Precondition**

- `object` must be valid and cannot be `null`.

- `key` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| object | The value to look in. |
| key    | The key to find.      |

**Returns**

The matching value, or `null` when `object` is not an object or the key is absent.

**See also**

json_parse(), json_array_get().

### json_parse()

`json_value_t * json_parse (arena_t * arena, const string * src, json_error_t * err)`

Parses a JSON document into an arena-owned value tree.

Parses strict RFC 8259 JSON: one top-level value surrounded by optional JSON whitespace (``, `\t`, `\n`, `\r`), with no trailing content. Strings must be valid UTF-8 and escapes decode to valid Unicode scalar values; lone surrogates and control characters are rejected. Numbers follow the JSON grammar and are stored following the rules documented on json_value_t. Integer tokens that fit in `i64`, or in `u64` above `INT64_MAX`, keep exact integer values; all other numbers convert to the nearest finite `f64`, and non-finite results are rejected. Duplicate object keys are allowed and the last value wins. Invalid escape sequences, malformed numbers, trailing commas, numeric tokens of 512 bytes or more, and nesting deeper than 512 are rejected.

All nodes, array backing, object backing, and decoded string bytes are allocated from `arena`. No individual frees are needed and no other allocator is touched. If parsing fails, the arena position is restored to where it was before the call, so a rejected input leaves no allocations behind.

> [!NOTE]
> When `err` is non-`null`, it is cleared on success and filled on failure. Passing `null` ignores error details. Duplicate object keys keep the first key's position and the last value.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input JSON text.                                 |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root value, or `null` when parsing fails.

**See also**

json_write(), json_object_get(), json_array_get().

### json_parse_big()

`json_value_t * json_parse_big (arena_t * arena, const string * src, json_error_t * err)`

Parses strict JSON with exact big-number preservation.

Behaves like json_parse(), except integer tokens outside the JSON_INT and JSON_UINT ranges and fractional or exponent tokens whose `f64` value is non-finite become JSON_BIG. A JSON_BIG value stores the validated token bytes unchanged in `as.big`, including its sign and exponent. Numbers that fit the normal integer or finite real types keep their usual types. The numeric token length cap and all other parsing rules and error semantics are unchanged.

All allocations come from `arena` and are rolled back on failure, as with json_parse().

> [!NOTE]
> `err` behaves exactly as in json_parse(). The JSON_BIG tag is only produced by this function and json_parse_jsonc_big().

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input JSON text.                                 |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root value, or `null` when parsing fails.

**See also**

json_parse(), json_parse_jsonc_big(), json_write().

### json_parse_jsonc()

`json_value_t * json_parse_jsonc (arena_t * arena, const string * src, json_error_t * err)`

Parses a JSONC document into an arena-owned value tree.

Accepts everything json_parse() accepts, plus `//` line comments, non-nested C-style block comments, and single-quoted strings. Single-quoted strings allow literal double quotes and decode `\"` and `\'`; double-quoted strings allow literal single quotes. Comments may appear wherever JSON whitespace may appear. Trailing commas, malformed comments, and invalid escapes remain errors.

Comments are attached to values as documented on json_comments_t. Values without adjacent comments have a `null` `comments` member. All allocations are rolled back when parsing fails, as with json_parse().

> [!NOTE]
> `err` behaves exactly as in json_parse(). Unterminated block comments report the error at the opening delimiter.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input JSONC text.                                |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root value, or `null` when parsing fails.

The root value, or `null` when parsing fails.

**See also**

json_parse(), json_parse_jsonc_big(), json_write_jsonc().

### json_parse_jsonc_big()

`json_value_t * json_parse_jsonc_big (arena_t * arena, const string * src, json_error_t * err)`

Parses JSONC with exact big-number preservation.

Accepts everything json_parse_jsonc() accepts, with the big-number rules of json_parse_big(). Comments attach to JSON_BIG values exactly as they do to other values.

> [!NOTE]
> `err` behaves exactly as in json_parse().

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input JSONC text.                                |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root value, or `null` when parsing fails.

**See also**

json_parse_jsonc(), json_parse_big(), json_write_jsonc().

### json_write()

`b32 json_write (string_builder_t * builder, const json_value_t * value)`

Writes a value tree as compact JSON text into a builder.

Appends the value to `builder` in compact form, with no added whitespace. Strings emit the minimal escapes required by RFC 8259: `\"`, `\\`, `\b`, `\f`, `\n`, `\r`, `\t`, and `\u00XX` for other control bytes. Valid UTF-8 is copied through unchanged. Real numbers use the shortest round-trip decimal representation, independent of locale. JSON_BIG values are validated against the JSON number grammar and copied verbatim. Non-finite reals, invalid big-number tokens, and invalid UTF-8 fail the write. Attached JSONC comments are ignored.

On failure the builder is restored to its exact state before the call, so no partial JSON is left behind.

> [!NOTE]
> Objects are written in entry order. Duplicate keys cannot occur in a parsed tree, so every key in `value` is unique.

**Precondition**

- `builder` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to. |
| value   | The root value to write.  |

**Returns**

`true` on success, or `false` on invalid UTF-8, a non-finite real, or an invalid big-number token.

**See also**

json_parse(), json_write_jsonc(), json_write_opts().

### json_write_jsonc()

`b32 json_write_jsonc (string_builder_t * builder, const json_value_t * value)`

Writes a value tree as compact JSONC text with comments.

Emits the same compact representation as json_write(), with attached leading, trailing, and container-inner comments emitted at their positions. Line comments are followed by a newline; block comments are emitted inline. Comments must not contain a newline in a line comment or a closing block delimiter in a block comment. Strings are always double-quoted and escaped as in json_write(), regardless of the input quote style.

On failure the builder is restored to its exact state before the call, so no partial output is left behind.

> [!NOTE]
> A tree from json_parse() has no comments and writes exactly as json_write() does.

**Precondition**

- `builder` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to. |
| value   | The root value to write.  |

**Returns**

`true` on success, or `false` on invalid UTF-8, a non-finite real, an invalid big-number token, or an invalid comment body.

**See also**

json_write(), json_parse_jsonc(), json_write_opts().

### json_write_opts()

`b32 json_write_opts (string_builder_t * builder, const json_value_t * value, const json_write_options_t * options)`

Writes a value tree with explicit formatting options.

Appends the value to `builder` using `options`. A `null` `options`, or a zero-initialized struct, writes compact strict JSON exactly as json_write() does. With `pretty` set, containers with entries put each entry on its own indented line, close delimiters return to their container's indentation, and empty containers stay inline. With `jsonc` set, attached comments are emitted as in json_write_jsonc(). In pretty mode, line comments use the configured newline sequence and entries continue on the next line at the current indentation.

Non-finite reals, invalid big-number tokens, invalid UTF-8, and invalid comment bodies fail the write, and the builder is restored to its exact state before the call.

> [!NOTE]
> Default compact writes keep the fast path of json_write(); the formatting checks are skipped when `pretty` is false.

**Precondition**

- `builder` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

- `options` may be `null` for compact strict JSON.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to.                           |
| value   | The root value to write.                            |
| options | Formatting options, or `null` for compact defaults. |

**Returns**

`true` on success, or `false` on invalid UTF-8, a non-finite real, an invalid big-number token, or an invalid comment body.

**See also**

json_write(), json_write_jsonc().

