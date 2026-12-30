# kdl_writer Struct Reference

Mutable writer state.

## Data Fields

- arena_t \* arena

- string_builder_t \* builder

- u64 start_len

- u64 start_cap

- u8 \* start_base

- u64 depth

- u32 indent

- b32 quote_all_names

- b32 ascii_only

- b32 trailing_newline

- b32 failed

- b32 after_newline

- kdl_writer_state_t state

## Detailed Description

Mutable writer state.

## Field Documentation

### after_newline

`b32 kdl_writer::after_newline`

Output currently ends just after LF.

### arena

`arena_t* kdl_writer::arena`

Arena for writer state.

### ascii_only

`b32 kdl_writer::ascii_only`

Escape non-ASCII string code points.

### builder

`string_builder_t* kdl_writer::builder`

Builder receiving output.

### depth

`u64 kdl_writer::depth`

Current child nesting depth.

### failed

`b32 kdl_writer::failed`

A failure occurred and was rolled back.

### indent

`u32 kdl_writer::indent`

Spaces per nesting level.

### quote_all_names

`b32 kdl_writer::quote_all_names`

Quote every node and property name.

### start_base

`u8* kdl_writer::start_base`

Builder base before the first emit.

### start_cap

`u64 kdl_writer::start_cap`

Builder capacity before the first emit.

### start_len

`u64 kdl_writer::start_len`

Builder length before the first emit.

### state

`kdl_writer_state_t kdl_writer::state`

Current emission state.

### trailing_newline

`b32 kdl_writer::trailing_newline`

Append a newline on finish.

The documentation for this struct was generated from the following file:

src/htils/kdl.c
