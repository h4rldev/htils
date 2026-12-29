# json_object_header Struct Reference

The hidden capacity and hash table of an object.

## Data Fields

- u64 cap

- u64 table_len

- u32 \* slots

## Detailed Description

The hidden capacity and hash table of an object.

Sits immediately before the public entry array in an arena allocation so json_object_t stays small and friendly to inspect.

## Field Documentation

### cap

`u64 json_object_header::cap`

Allocated entry slots.

### slots

`u32* json_object_header::slots`

Hash slot indexes plus one, or `null`.

### table_len

`u64 json_object_header::table_len`

Number of hash slots, or `0` when not built.

The documentation for this struct was generated from the following file:

src/htils/json.c
