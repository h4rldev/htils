# json_write_frame_pretty Struct Reference

One pretty-writer container frame on the explicit stack.

## Data Fields

- const json_value_t \* container

- u64 index

- b32 comma_emitted

## Detailed Description

One pretty-writer container frame on the explicit stack.

## Field Documentation

### comma_emitted

`b32 json_write_frame_pretty::comma_emitted`

Comma for the current child was emitted early.

### container

`const json_value_t* json_write_frame_pretty::container`

The array or object being written.

### index

`u64 json_write_frame_pretty::index`

The next child index to write.

The documentation for this struct was generated from the following file:

src/htils/json.c
