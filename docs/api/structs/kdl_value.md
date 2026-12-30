# kdl_value Struct Reference

One parsed KDL value with an optional type annotation.

`#include <kdl.h>`

## Data Fields

- kdl_value_type_t type

- string annotation

- union {

  -    b32 boolean

  -    i64 integer

  -    u64 unsigned_integer

  -    f64 real

  -    string text

- } as

## Detailed Description

One parsed KDL value with an optional type annotation.

Read `type` first, then the matching member of `as`. `annotation` is the decoded annotation without parentheses, or a zero-length string when absent. String bytes are owned by the parser's scratch arena and remain valid only until the next kdl_parser_next() call.

## Field Documentation

### annotation

`string kdl_value::annotation`

Decoded type annotation, or empty.

### \[union\]

`union { ... } kdl_value::as`

Payload selected by `type`.

### boolean

`b32 kdl_value::boolean`

Payload for KDL_VALUE_BOOL.

### integer

`i64 kdl_value::integer`

Payload for KDL_VALUE_INT.

### real

`f64 kdl_value::real`

Payload for KDL_VALUE_REAL.

### text

`string kdl_value::text`

Payload for KDL_VALUE_STRING or BIG.

### type

`kdl_value_type_t kdl_value::type`

The active member of `as`.

### unsigned_integer

`u64 kdl_value::unsigned_integer`

Payload for KDL_VALUE_UINT.

The documentation for this struct was generated from the following file:

include/htils/kdl.h
