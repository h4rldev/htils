# json_writer Struct Reference

Mutable output state for one write call.

## Data Fields

- arena_t \* arena

- u8 \* base

- u8 \* cursor

- u8 \* end

- b32 failed

- b32 jsonc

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

### cursor

`u8* json_writer::cursor`

Next output byte.

### end

`u8* json_writer::end`

One past the last capacity byte.

### failed

`b32 json_writer::failed`

Set when the output size overflows.

### jsonc

`b32 json_writer::jsonc`

Emit attached JSONC comments.

The documentation for this struct was generated from the following file:

src/htils/json.c
