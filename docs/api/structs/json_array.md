# json_array Struct Reference

A parsed JSON array.

`#include <json.h>`

## Data Fields

- json_value_t \*\* items

- u64 len

## Detailed Description

A parsed JSON array.

Elements are stored as pointers in input order, and the array is allocated in the parse arena with the rest of the result.

> [!NOTE]
> An empty array has a `null` `items` and a `len` of `0`.

## Field Documentation

### items

`json_value_t** json_array::items`

Element pointers in order, or `null` when empty.

### len

`u64 json_array::len`

Number of elements.

The documentation for this struct was generated from the following file:

include/htils/json.h
