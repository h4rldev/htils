# include/htils/json.h File Reference

JSON parsing and writing over arena-owned values.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <htils/string_builder.h>

## Data Structures

- struct json_array

  A parsed JSON array.

- struct json_object_entry

  One key/value pair in a JSON object.

- struct json_object

  A parsed JSON object.

- struct json_value

  A JSON value with a tagged union payload.

- struct json_error

  Details for a failed json_parse().

## Typedefs

- typedef enum json_type json_type_t

  The kind of a json_value_t.

- typedef struct json_value json_value_t

- typedef struct json_object_entry json_object_entry_t

- typedef struct json_array json_array_t

  A parsed JSON array.

- typedef struct json_object json_object_t

  A parsed JSON object.

- typedef struct json_error json_error_t

  Details for a failed json_parse().

## Enumerations

- enum json_type { JSON_NULL , JSON_BOOL , JSON_INT , JSON_UINT , JSON_REAL , JSON_STRING , JSON_ARRAY , JSON_OBJECT }

  The kind of a json_value_t.

## Functions

- json_value_t \* json_parse (arena_t \*arena, const string \*src, json_error_t \*err)

  Parses a JSON document into an arena-owned value tree.

- b32 json_write (string_builder_t \*builder, const json_value_t \*value)

  Writes a value tree as compact JSON text into a builder.

- const json_value_t \* json_object_get (const json_value_t \*object, const string \*key)

  Looks up an object entry by key.

- const json_value_t \* json_array_get (const json_value_t \*array, u64 index)

  Returns an array element by index.

## Detailed Description

JSON parsing and writing over arena-owned values.

## Typedef Documentation

### json_array_t

`typedef struct json_array json_array_t`

A parsed JSON array.

Elements are stored as pointers in input order, and the array is allocated in the parse arena with the rest of the result.

> [!NOTE]
> An empty array has a `null` `items` and a `len` of `0`.

### json_error_t

`typedef struct json_error json_error_t`

Details for a failed json_parse().

The message points at static ASCII text and never allocates. `offset`, `line`, and `column` locate the failing byte in the input; `line` and `column` are 1-based and `column` counts bytes since the last newline. On success `message` is `null` and the numeric fields are `0`.

### json_object_entry_t

`typedef struct json_object_entry json_object_entry_t`

### json_object_t

`typedef struct json_object json_object_t`

A parsed JSON object.

Entries are stored in first-insertion order. A duplicate key replaces the earlier value in place and keeps the first key's position.

> [!NOTE]
> An empty object has a `null` `entries` and a `len` of `0`.

### json_type_t

`typedef enum json_type json_type_t`

The kind of a json_value_t.

### json_value_t

`typedef struct json_value json_value_t`

## Enumeration Type Documentation

### json_type

`enum json_type`

The kind of a json_value_t.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| JSON_NULL   | `null`.                                              |
| JSON_BOOL   | `true` or `false`.                                   |
| JSON_INT    | Signed 64-bit integer.                               |
| JSON_UINT   | Unsigned 64-bit integer, used above `INT64_MAX`.     |
| JSON_REAL   | Double precision number with a fraction or exponent. |
| JSON_STRING | UTF-8 text.                                          |
| JSON_ARRAY  | Ordered sequence of values.                          |
| JSON_OBJECT | Ordered set of key/value pairs.                      |

## Function Documentation

### json_array_get()

`const json_value_t * json_array_get (const json_value_t * array, u64 index)`

Returns an array element by index.

**Precondition**

- `array` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| array | The value to look in.         |
| index | The zero-based element index. |

**Returns**

The element at `index`, or `null` when `array` is not an array or `index` is out of range.

**See also**

json_parse(), json_object_get().

### json_object_get()

`const json_value_t * json_object_get (const json_value_t * object, const string * key)`

Looks up an object entry by key.

The lookup is linear for small objects and uses a hash table once an object grows past a small threshold. The key is compared by exact bytes.

**Precondition**

- `object` must be valid and cannot be `null`.

- `key` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| object | The value to look in. |
| key    | The key to find.      |

**Returns**

The matching value, or `null` when `object` is not an object or the key is absent.

**See also**

json_parse(), json_array_get().

### json_parse()

`json_value_t * json_parse (arena_t * arena, const string * src, json_error_t * err)`

Parses a JSON document into an arena-owned value tree.

Parses strict RFC 8259 JSON: one top-level value surrounded by optional JSON whitespace (``, `\t`, `\n`, `\r`), with no trailing content. Strings must be valid UTF-8 and escapes decode to valid Unicode scalar values; lone surrogates and control characters are rejected. Numbers follow the JSON grammar and are stored following the rules documented on json_value_t. Integer tokens that fit in `i64`, or in `u64` above `INT64_MAX`, keep exact integer values; all other numbers convert to the nearest finite `f64`, and non-finite results are rejected. Duplicate object keys are allowed and the last value wins. Invalid escape sequences, malformed numbers, trailing commas, numeric tokens of 512 bytes or more, and nesting deeper than 512 are rejected.

All nodes, array backing, object backing, and decoded string bytes are allocated from `arena`. No individual frees are needed and no other allocator is touched. If parsing fails, the arena position is restored to where it was before the call, so a rejected input leaves no allocations behind.

> [!NOTE]
> When `err` is non-`null`, it is cleared on success and filled on failure. Passing `null` ignores error details. Duplicate object keys keep the first key's position and the last value.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input JSON text.                                 |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root value, or `null` when parsing fails.

**See also**

json_write(), json_object_get(), json_array_get().

### json_write()

`b32 json_write (string_builder_t * builder, const json_value_t * value)`

Writes a value tree as compact JSON text into a builder.

Appends the value to `builder` in compact form, with no added whitespace. Strings emit the minimal escapes required by RFC 8259: `\"`, `\\`, `\b`, `\f`, `\n`, `\r`, `\t`, and `\u00XX` for other control bytes. Valid UTF-8 is copied through unchanged. Real numbers use the shortest round-trip decimal representation, independent of locale. Non-finite reals and invalid UTF-8 fail the write.

On failure the builder is restored to its exact state before the call, so no partial JSON is left behind.

> [!NOTE]
> Objects are written in entry order. Duplicate keys cannot occur in a parsed tree, so every key in `value` is unique.

**Precondition**

- `builder` must be valid and cannot be `null`.

- `value` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| builder | The builder to append to. |
| value   | The root value to write.  |

**Returns**

`true` on success, or `false` on invalid UTF-8 or a non-finite real.

**See also**

json_parse().

