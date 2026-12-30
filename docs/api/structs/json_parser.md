# json_parser Struct Reference

Mutable state for one parse call.

## Data Fields

- arena_t \* arena

- const u8 \* base

- u64 len

- u64 pos

- b32 jsonc

- b32 big

- const cstr \* message

- u64 offset

- json_value_t \* block

- u64 block_used

- u8 \* scratch

- u64 scratch_left

- json_comment_list_t pending

- u64 pending_cap

## Detailed Description

Mutable state for one parse call.

## Field Documentation

### arena

`arena_t* json_parser::arena`

Arena all result allocations come from.

### base

`const u8* json_parser::base`

Input bytes.

### big

`b32 json_parser::big`

Preserve out-of-range numbers as JSON_BIG.

### block

`json_value_t* json_parser::block`

Current value block.

### block_used

`u64 json_parser::block_used`

Values used in the current block.

### jsonc

`b32 json_parser::jsonc`

Accept comments and single-quoted strings.

### len

`u64 json_parser::len`

Input length in bytes.

### message

`const cstr* json_parser::message`

First error message, or `null`.

### offset

`u64 json_parser::offset`

First error byte offset.

### pending

`json_comment_list_t json_parser::pending`

Comments skipped but not attached yet.

### pending_cap

`u64 json_parser::pending_cap`

Allocated slots in `pending`.

### pos

`u64 json_parser::pos`

Current read offset.

### scratch

`u8* json_parser::scratch`

Current string slab cursor.

### scratch_left

`u64 json_parser::scratch_left`

Bytes left in the current string slab.

The documentation for this struct was generated from the following file:

src/htils/json.c
