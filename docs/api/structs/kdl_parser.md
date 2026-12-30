# kdl_parser Struct Reference

Mutable parser state shared by the pull parser and validator.

## Data Fields

- arena_t \* arena

- arena_t \* scratch

- u64 scratch_pos

- const u8 \* base

- u64 len

- u64 pos

- u32 max_depth

- u32 depth

- b32 validate_only

- b32 started

- b32 eof_reached

- b32 failed

- b32 finished

- const cstr \* message

- u64 err_offset

- u32 err_line

- u32 err_column

- kdl_frame_t \* frames

- u64 frame_len

- u64 frame_cap

## Detailed Description

Mutable parser state shared by the pull parser and validator.

## Field Documentation

### arena

`arena_t* kdl_parser::arena`

Arena for parser state and rewritten bytes.

### base

`const u8* kdl_parser::base`

Bytes being parsed.

### depth

`u32 kdl_parser::depth`

Number of currently open child blocks.

### eof_reached

`b32 kdl_parser::eof_reached`

End of document event has been returned.

### err_column

`u32 kdl_parser::err_column`

One-based error byte column.

### err_line

`u32 kdl_parser::err_line`

One-based error line.

### err_offset

`u64 kdl_parser::err_offset`

Error byte offset.

### failed

`b32 kdl_parser::failed`

A syntax error was recorded.

### finished

`b32 kdl_parser::finished`

Validation reached the end without error.

### frame_cap

`u64 kdl_parser::frame_cap`

Frames allocated in `frames`.

### frame_len

`u64 kdl_parser::frame_len`

Frames currently in use.

### frames

`kdl_frame_t* kdl_parser::frames`

Open node frames.

### len

`u64 kdl_parser::len`

Length of `base` in bytes.

### max_depth

`u32 kdl_parser::max_depth`

Maximum open child blocks.

### message

`const cstr* kdl_parser::message`

Static error message, or `null`.

### pos

`u64 kdl_parser::pos`

Current byte offset.

### scratch

`arena_t* kdl_parser::scratch`

Scratch arena for decoded event strings.

### scratch_pos

`u64 kdl_parser::scratch_pos`

Scratch position cleared on every next call.

### started

`b32 kdl_parser::started`

Document prologue has been consumed.

### validate_only

`b32 kdl_parser::validate_only`

Suppress events and decoded output storage.

The documentation for this struct was generated from the following file:

src/htils/kdl.c
