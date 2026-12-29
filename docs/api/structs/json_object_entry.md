# json_object_entry Struct Reference

One key/value pair in a JSON object.

`#include <json.h>`

## Data Fields

- string key

- json_value_t \* value

## Detailed Description

One key/value pair in a JSON object.

## Field Documentation

### key

`string json_object_entry::key`

Decoded UTF-8 key.

### value

`json_value_t* json_object_entry::value`

Value for the key, never `null` in a parsed tree.

The documentation for this struct was generated from the following file:

include/htils/json.h
