# json_writer Struct Reference

Mutable output state for one write call.

## Data Fields

- arena_t \* arena

- u8 \* base

- u8 \* cursor

- u8 \* end

- b32 failed

- b32 jsonc

- b32 pretty

- b32 trailing_newline

- u32 indent_width

- json_indent_kind_t indent_kind

- json_newline_kind_t newline

- json_colon_style_t colon_style

## Detailed Description

Mutable output state for one write call.

Writes into the builder's current buffer until a growth is needed, then allocates a larger buffer from the arena. The builder is only updated on commit, so a failed write leaves it untouched.

## Field Documentation

### arena

`arena_t* json_writer::arena`

Arena used for buffer growth.

### base

`u8* json_writer::base`

Current output buffer.

### colon_style

`json_colon_style_t json_writer::colon_style`

Spacing after a key's colon.

### cursor

`u8* json_writer::cursor`

Next output byte.

### end

`u8* json_writer::end`

One past the last capacity byte.

### failed

`b32 json_writer::failed`

Set when the output size overflows.

### indent_kind

`json_indent_kind_t json_writer::indent_kind`

Indentation unit per level.

### indent_width

`u32 json_writer::indent_width`

Spaces per indent level, or `0` for two.

### jsonc

`b32 json_writer::jsonc`

Emit attached JSONC comments.

### newline

`json_newline_kind_t json_writer::newline`

Line ending for pretty output.

### pretty

`b32 json_writer::pretty`

Emit newlines and indentation.

### trailing_newline

`b32 json_writer::trailing_newline`

Append one newline after the root value.

The documentation for this struct was generated from the following file:

src/htils/json.c
