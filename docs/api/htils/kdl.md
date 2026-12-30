# include/htils/kdl.h File Reference

Strict KDL v2 parsing, validation, and writing.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <htils/string_builder.h>

## Data Structures

- struct kdl_error

  Details for a failed KDL operation.

- struct kdl_parse_options

  Options for kdl_parser_init() and kdl_validate().

- struct kdl_value

  One parsed KDL value with an optional type annotation.

- struct kdl_event

  One pull-parser event.

- struct kdl_write_options

  Options for kdl_writer_init().

## Typedefs

- typedef struct kdl_parser kdl_parser_t

- typedef struct kdl_writer kdl_writer_t

- typedef struct kdl_error kdl_error_t

  Details for a failed KDL operation.

- typedef b32(\* kdl_rewrite_fn) (void \*user, arena_t \*arena, const string \*src, string \*out, kdl_error_t \*err)

  Rewrites source before parsing or validation.

- typedef struct kdl_parse_options kdl_parse_options_t

  Options for kdl_parser_init() and kdl_validate().

- typedef enum kdl_event_type kdl_event_type_t

  The kind of a parser event.

- typedef enum kdl_value_type kdl_value_type_t

  The kind of a parsed value.

- typedef struct kdl_value kdl_value_t

  One parsed KDL value with an optional type annotation.

- typedef struct kdl_event kdl_event_t

  One pull-parser event.

- typedef struct kdl_write_options kdl_write_options_t

  Options for kdl_writer_init().

## Enumerations

- enum kdl_event_type { KDL_EVENT_EOF , KDL_EVENT_START_NODE , KDL_EVENT_END_NODE , KDL_EVENT_ARGUMENT , KDL_EVENT_PROPERTY }

  The kind of a parser event.

- enum kdl_value_type { KDL_VALUE_NULL , KDL_VALUE_BOOL , KDL_VALUE_INT , KDL_VALUE_UINT , KDL_VALUE_REAL , KDL_VALUE_BIG , KDL_VALUE_STRING }

  The kind of a parsed value.

## Functions

- kdl_parser_t \* kdl_parser_init (arena_t \*arena, arena_t \*scratch, const string \*src, const kdl_parse_options_t \*options, kdl_error_t \*err)

  Creates a KDL pull parser.

- b32 kdl_parser_next (kdl_parser_t \*parser, kdl_event_t \*event, kdl_error_t \*err)

  Advances a parser to the next event.

- b32 kdl_validate (arena_t \*arena, const string \*src, const kdl_parse_options_t \*options, kdl_error_t \*err)

  Validates a KDL document without building values.

- kdl_writer_t \* kdl_writer_init (arena_t \*arena, string_builder_t \*builder, const kdl_write_options_t \*options)

  Creates a streaming KDL writer.

- b32 kdl_writer_emit_node (kdl_writer_t \*writer, const string \*name, const string \*annotation)

  Starts a new node at the current nesting level.

- b32 kdl_writer_emit_arg (kdl_writer_t \*writer, const kdl_value_t \*value)

  Emits an argument for the current node.

- b32 kdl_writer_emit_property (kdl_writer_t \*writer, const string \*name, const kdl_value_t \*value)

  Emits a property for the current node.

- b32 kdl_writer_begin_children (kdl_writer_t \*writer)

  Opens a child block for the current node.

- b32 kdl_writer_end_children (kdl_writer_t \*writer)

  Closes the innermost child block.

- b32 kdl_writer_finish (kdl_writer_t \*writer)

  Finishes the document.

## Detailed Description

Strict KDL v2 parsing, validation, and writing.

## Typedef Documentation

### kdl_error_t

`typedef struct kdl_error kdl_error_t`

Details for a failed KDL operation.

On success these fields are cleared to `null` and `0`. On failure `message` points at static ASCII text and `offset`, `line`, and `column` locate the failing byte in the text being parsed. `line` and `column` are one-based and `column` counts bytes since the last newline. When a rewrite hook changes the source, locations refer to the rewritten text.

> [!NOTE]
> A null `message` means success. Passing a null error pointer to any KDL function ignores error details.

### kdl_event_t

`typedef struct kdl_event kdl_event_t`

One pull-parser event.

Read `type` first, then the matching member of `as`. Child blocks produce nested KDL_EVENT_START_NODE and KDL_EVENT_END_NODE pairs without separate child begin or end events. All decoded strings are owned by the parser's scratch arena and remain valid only until the next kdl_parser_next() call.

### kdl_event_type_t

`typedef enum kdl_event_type kdl_event_type_t`

The kind of a parser event.

### kdl_parse_options_t

`typedef struct kdl_parse_options kdl_parse_options_t`

Options for kdl_parser_init() and kdl_validate().

A zero-initialized struct selects strict KDL v2 with a nesting cap of 512 and no rewrite. A null options pointer behaves like a zero struct.

### kdl_parser_t

`typedef struct kdl_parser kdl_parser_t`

### kdl_rewrite_fn

`typedef b32(* kdl_rewrite_fn) (void *user, arena_t *arena, const string *src, string *out, kdl_error_t *err)`

Rewrites source before parsing or validation.

The hook runs once before scanning. Returning a string with the same base and length as `src` borrows the input with no copy. Otherwise `out` must point at bytes allocated from `arena`. Returning `false` stops the operation and forwards the hook's `kdl_error_t`.

**Precondition**

- `user` may be any pointer.

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `out` cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| user  | Opaque caller data from the parse options.                   |
| arena | The arena for an allocated rewrite, or `null` for borrowing. |
| src   | The original source text.                                    |
| out   | Receives the source to scan.                                 |
| err   | Optional destination for failure details, or `null`.         |

**Returns**

`true` on success, or `false` with `err` filled on failure.

**See also**

kdl_parse_options_t, kdl_parser_init(), kdl_validate().

### kdl_value_t

`typedef struct kdl_value kdl_value_t`

One parsed KDL value with an optional type annotation.

Read `type` first, then the matching member of `as`. `annotation` is the decoded annotation without parentheses, or a zero-length string when absent. String bytes are owned by the parser's scratch arena and remain valid only until the next kdl_parser_next() call.

### kdl_value_type_t

`typedef enum kdl_value_type kdl_value_type_t`

The kind of a parsed value.

Keyword numbers `#inf`, `#-inf`, and `#nan`, integers outside the `i64` and `u64` ranges, and reals outside finite `f64` are preserved as KDL_VALUE_BIG with the exact source token in `as.text`.

### kdl_write_options_t

`typedef struct kdl_write_options kdl_write_options_t`

Options for kdl_writer_init().

A zero-initialized struct writes canonical strict KDL v2 with four-space indentation, bare names where legal, minimal escaping, LF newlines, and no trailing newline. A null options pointer behaves like a zero struct.

### kdl_writer_t

`typedef struct kdl_writer kdl_writer_t`

## Enumeration Type Documentation

### kdl_event_type

`enum kdl_event_type`

The kind of a parser event.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| KDL_EVENT_EOF        | End of document.                                |
| KDL_EVENT_START_NODE | A node opened; arguments and properties follow. |
| KDL_EVENT_END_NODE   | The matching node closed.                       |
| KDL_EVENT_ARGUMENT   | A positional argument.                          |
| KDL_EVENT_PROPERTY   | A named property.                               |

### kdl_value_type

`enum kdl_value_type`

The kind of a parsed value.

Keyword numbers `#inf`, `#-inf`, and `#nan`, integers outside the `i64` and `u64` ranges, and reals outside finite `f64` are preserved as KDL_VALUE_BIG with the exact source token in `as.text`.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| KDL_VALUE_NULL   | `#null`.                                             |
| KDL_VALUE_BOOL   | `#true` or `#false`.                                 |
| KDL_VALUE_INT    | Signed integer in `as.integer`.                      |
| KDL_VALUE_UINT   | Unsigned integer above `INT64_MAX` in `as.uinteger`. |
| KDL_VALUE_REAL   | Finite real in `as.real`.                            |
| KDL_VALUE_BIG    | Exact out-of-range number token in `as.text`.        |
| KDL_VALUE_STRING | Decoded string in `as.text`.                         |

## Function Documentation

### kdl_parser_init()

`kdl_parser_t * kdl_parser_init (arena_t * arena, arena_t * scratch, const string * src, const kdl_parse_options_t * options, kdl_error_t * err)`

Creates a KDL pull parser.

Runs the optional rewrite hook once and prepares a parser over the resulting bytes. Parser state and rewritten bytes come from `arena`; the original source is borrowed and must outlive the parser. Decoded event strings come from `scratch`, which is cleared on every kdl_parser_next() call and must be dedicated to this parser. Common tokens without escapes point directly into the source.

> [!NOTE]
> Returns `null` only when the rewrite hook fails or returns an invalid source. Grammar errors are reported by kdl_parser_next(). A null `options` pointer selects strict KDL v2 with the default depth cap.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `scratch` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `options` may be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena   | The arena for parser state and rewritten bytes.           |
| scratch | The dedicated arena for decoded event strings.            |
| src     | The input KDL source.                                     |
| options | Optional parse options, or `null`.                        |
| err     | Optional destination for hook failure details, or `null`. |

**Returns**

A new parser, or `null` when initialization fails.

**See also**

kdl_parser_next(), kdl_validate().

### kdl_parser_next()

`b32 kdl_parser_next (kdl_parser_t * parser, kdl_event_t * event, kdl_error_t * err)`

Advances a parser to the next event.

Clears the scratch arena before decoding the next event. On success `event` receives the next event and `err` is cleared. At the end of the document `event` has type KDL_EVENT_EOF. On the first syntax error this returns `false` with `err` filled; later calls return `false` without reading further input.

> [!NOTE]
> Event string bytes are valid only until the next call. Passing a null `err` ignores error details. Calling repeatedly after EOF returns EOF.

**Precondition**

- `parser` must be valid and cannot be `null`.

- `event` cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| parser | The parser to advance.                               |
| event  | Receives the next event.                             |
| err    | Optional destination for failure details, or `null`. |

**Returns**

`true` with an event, or `false` on a syntax error.

**See also**

kdl_parser_init(), kdl_event_t.

### kdl_validate()

`b32 kdl_validate (arena_t * arena, const string * src, const kdl_parse_options_t * options, kdl_error_t * err)`

Validates a KDL document without building values.

Runs the same grammar, rewrite hook, depth cap, and numeric limits as the parser, but emits no events and stores no decoded strings. Decoded multiline strings use only transient local or temporary storage. Without a hook no arena allocation survives the call; with a hook, rewritten bytes are allocated inside a temporary arena mark and rolled back before returning.

> [!NOTE]
> On success `err` is cleared; on failure it receives the first error. A null `options` pointer selects strict KDL v2 with the default depth cap.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `options` may be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena   | The arena for temporary allocations during validation. |
| src     | The input KDL source.                                  |
| options | Optional parse options, or `null`.                     |
| err     | Optional destination for failure details, or `null`.   |

**Returns**

`true` when the whole document is valid, otherwise `false`.

**See also**

kdl_parser_init(), kdl_parser_next().

### kdl_writer_begin_children()

`b32 kdl_writer_begin_children (kdl_writer_t * writer)`

Opens a child block for the current node.

Finishes the current node header and increases the nesting level. Child nodes are then emitted with kdl_writer_emit_node(). The block must be closed with kdl_writer_end_children().

**Precondition**

`writer` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer | The writer state. |

**Returns**

`true` on success, or `false` on failure.

**See also**

kdl_writer_end_children(), kdl_writer_finish().

### kdl_writer_emit_arg()

`b32 kdl_writer_emit_arg (kdl_writer_t * writer, const kdl_value_t * value)`

Emits an argument for the current node.

Requires an open node header. Fails after children have opened or when the value is invalid.

**Precondition**

- `writer` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer | The writer state.           |
| value  | The argument value to emit. |

**Returns**

`true` on success, or `false` on failure.

**See also**

kdl_writer_emit_property(), kdl_writer_emit_node().

### kdl_writer_emit_node()

`b32 kdl_writer_emit_node (kdl_writer_t * writer, const string * name, const string * annotation)`

Starts a new node at the current nesting level.

Finishes the previous node's header if one is open, emits its indentation, and writes the node annotation and name. `annotation` is omitted when empty. A null annotation is treated as empty.

**Precondition**

- `writer` must be valid and cannot be `null`.

- `name` must be valid and cannot be `null`.

- `annotation` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer     | The writer state.                                        |
| name       | The node name.                                           |
| annotation | Optional node annotation without parentheses, or `null`. |

**Returns**

`true` on success, or `false` on failure.

**See also**

kdl_writer_emit_arg(), kdl_writer_begin_children().

### kdl_writer_emit_property()

`b32 kdl_writer_emit_property (kdl_writer_t * writer, const string * name, const kdl_value_t * value)`

Emits a property for the current node.

Requires an open node header. The property name uses bare or quoted syntax according to the options and validity rules.

**Precondition**

- `writer` must be valid and cannot be `null`.

- `name` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer | The writer state.           |
| name   | The property name.          |
| value  | The property value to emit. |

**Returns**

`true` on success, or `false` on failure.

**See also**

kdl_writer_emit_arg(), kdl_writer_emit_node().

### kdl_writer_end_children()

`b32 kdl_writer_end_children (kdl_writer_t * writer)`

Closes the innermost child block.

Finishes the last child node if its header is still open, then writes the closing brace at the parent's indentation.

**Precondition**

`writer` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer | The writer state. |

**Returns**

`true` on success, or `false` when no child block is open or after an earlier failure.

**See also**

kdl_writer_begin_children(), kdl_writer_finish().

### kdl_writer_finish()

`b32 kdl_writer_finish (kdl_writer_t * writer)`

Finishes the document.

Requires every child block to be closed and the writer to be in a valid top-level state. Optionally appends one final newline. The writer must not be used to emit more nodes after a successful finish.

**Precondition**

`writer` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| writer | The writer state. |

**Returns**

`true` on success, or `false` on an invalid state or earlier failure.

**See also**

kdl_writer_init(), kdl_writer_emit_node().

### kdl_writer_init()

`kdl_writer_t * kdl_writer_init (arena_t * arena, string_builder_t * builder, const kdl_write_options_t * options)`

Creates a streaming KDL writer.

The writer appends to `builder`. On the first failure it restores `builder` to its exact contents and position before the first emit, marks the writer failed, and makes every later call return `false`. Output is strict KDL v2 and round-trips through the parser and validator.

> [!NOTE]
> A null `options` pointer selects canonical defaults. The writer retains the builder and its arena; both must outlive the writer.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `builder` must be valid and cannot be `null`.

- `options` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena   | The arena for writer state.        |
| builder | The builder receiving KDL output.  |
| options | Optional write options, or `null`. |

**Returns**

A new writer.

**See also**

kdl_writer_emit_node(), kdl_writer_finish().

