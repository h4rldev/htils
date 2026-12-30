# json_value Struct Reference

A JSON value with a tagged union payload.

`#include <json.h>`

## Data Fields

- json_type_t type

- json_comments_t \* comments

- union {

  -    b32 boolean

  -    i64 integer

  -    u64 uinteger

  -    f64 real

  -    string big

  -    string string

  -    json_array_t array

  -    json_object_t object

- } as

## Detailed Description

A JSON value with a tagged union payload.

Read `type` first, then the matching member of `as`. Nodes and their strings are allocated in the arena passed to json_parse() or json_parse_jsonc(), so the tree is valid until the arena is reset or freed.

> [!NOTE]
> Numbers are stored as JSON_INT for values in the signed 64-bit range, JSON_UINT for positive integers above `INT64_MAX` that fit in 64 bits, and JSON_REAL otherwise. A value outside the finite double range is rejected by json_parse(). json_parse_big() and json_parse_jsonc_big() store exact number tokens outside those ranges as JSON_BIG instead. The `comments` member is `null` unless the value came from json_parse_jsonc() or json_parse_jsonc_big() with adjacent comments.

## Field Documentation

### array

`json_array_t json_value::array`

Elements for JSON_ARRAY.

### \[union\]

`union { ... } json_value::as`

Payload selected by `type`.

### big

`string json_value::big`

Exact token for JSON_BIG.

### boolean

`b32 json_value::boolean`

`true` or `false` for JSON_BOOL.

### comments

`json_comments_t* json_value::comments`

Attached comments, or `null`.

### integer

`i64 json_value::integer`

Value for JSON_INT.

### object

`json_object_t json_value::object`

Entries for JSON_OBJECT.

### real

`f64 json_value::real`

Value for JSON_REAL.

### string

`string json_value::string`

Text for JSON_STRING.

### type

`json_type_t json_value::type`

The active member of `as`.

### uinteger

`u64 json_value::uinteger`

Value for JSON_UINT.

The documentation for this struct was generated from the following file:

include/htils/json.h
