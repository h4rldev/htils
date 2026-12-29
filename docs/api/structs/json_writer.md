# json_writer Struct Reference

Mutable output state for one write call.

## Data Fields

- arena_t \* arena

- u8 \* base

- u64 len

- u64 cap

- b32 failed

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

### cap

`u64 json_writer::cap`

Capacity of `base` in bytes.

### failed

`b32 json_writer::failed`

Set when the output size overflows.

### len

`u64 json_writer::len`

Bytes written so far.

The documentation for this struct was generated from the following file:

src/htils/json.c
