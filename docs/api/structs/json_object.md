# json_object Struct Reference

A parsed JSON object.

`#include <json.h>`

## Data Fields

- json_object_entry_t \* entries

- u64 len

## Detailed Description

A parsed JSON object.

Entries are stored in first-insertion order. A duplicate key replaces the earlier value in place and keeps the first key's position.

> [!NOTE]
> An empty object has a `null` `entries` and a `len` of `0`.

## Field Documentation

### entries

`json_object_entry_t* json_object::entries`

Entries in order, or `null` when empty.

### len

`u64 json_object::len`

Number of distinct keys.

The documentation for this struct was generated from the following file:

include/htils/json.h
