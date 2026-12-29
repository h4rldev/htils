#ifndef HTILS_JSON_H
#define HTILS_JSON_H

/**
 * @file json.h
 * @brief JSON parsing and writing over arena-owned values.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>
#include <htils/string_builder.h>

/***********************************/

/**
 * @brief The kind of a \ref json_value_t.
 */
typedef enum json_type {
  JSON_NULL,   /**< `null`. */
  JSON_BOOL,   /**< `true` or `false`. */
  JSON_INT,    /**< Signed 64-bit integer. */
  JSON_UINT,   /**< Unsigned 64-bit integer, used above `INT64_MAX`. */
  JSON_REAL,   /**< Double precision number with a fraction or exponent. */
  JSON_STRING, /**< UTF-8 text. */
  JSON_ARRAY,  /**< Ordered sequence of values. */
  JSON_OBJECT, /**< Ordered set of key/value pairs. */
} json_type_t;

//
//
//

typedef struct json_value json_value_t;
typedef struct json_object_entry json_object_entry_t;

//
//
//

/**
 * @brief A parsed JSON array.
 *
 * @details Elements are stored as pointers in input order, and the array is
 * allocated in the parse arena with the rest of the result.
 *
 * @note An empty array has a `null` @c items and a @c len of `0`.
 */
typedef struct json_array {
  json_value_t **items; /**< Element pointers in order, or `null` when empty. */
  u64 len;              /**< Number of elements. */
} json_array_t;

//
//
//

/**
 * @brief One key/value pair in a JSON object.
 */
struct json_object_entry {
  string key;          /**< Decoded UTF-8 key. */
  json_value_t *value; /**< Value for the key, never `null` in a parsed tree. */
};

//
//
//

/**
 * @brief A parsed JSON object.
 *
 * @details Entries are stored in first-insertion order. A duplicate key
 * replaces the earlier value in place and keeps the first key's position.
 *
 * @note An empty object has a `null` @c entries and a @c len of `0`.
 */
typedef struct json_object {
  json_object_entry_t *entries; /**< Entries in order, or `null` when empty. */
  u64 len;                      /**< Number of distinct keys. */
} json_object_t;

//
//
//

/**
 * @brief A JSON value with a tagged union payload.
 *
 * @details Read @c type first, then the matching member of @c as. Nodes and
 * their strings are allocated in the arena passed to \ref json_parse(), so the
 * tree is valid until the arena is reset or freed.
 *
 * @note Numbers are stored as \ref JSON_INT for values in the signed 64-bit
 * range, \ref JSON_UINT for positive integers above `INT64_MAX` that fit in
 * 64 bits, and \ref JSON_REAL otherwise. Arbitrary precision numbers are not
 * represented; a value outside the finite double range is rejected by
 * \ref json_parse().
 */
struct json_value {
  json_type_t type; /**< The active member of @c as. */
  union {
    b32 boolean;          /**< `true` or `false` for \ref JSON_BOOL. */
    i64 integer;          /**< Value for \ref JSON_INT. */
    u64 uinteger;         /**< Value for \ref JSON_UINT. */
    f64 real;             /**< Value for \ref JSON_REAL. */
    string string;        /**< Text for \ref JSON_STRING. */
    json_array_t array;   /**< Elements for \ref JSON_ARRAY. */
    json_object_t object; /**< Entries for \ref JSON_OBJECT. */
  } as;                   /**< Payload selected by @c type. */
};

//
//
//

/**
 * @brief Details for a failed \ref json_parse().
 *
 * @details The message points at static ASCII text and never allocates.
 * @c offset, @c line, and @c column locate the failing byte in the input;
 * @c line and @c column are 1-based and @c column counts bytes since the last
 * newline. On success @c message is `null` and the numeric fields are `0`.
 */
typedef struct json_error {
  const cstr *message; /**< Static ASCII reason, or `null` on success. */
  u64 offset;          /**< Byte offset of the failure in the input. */
  u32 line;            /**< One-based line of the failure, or `0`. */
  u32 column;          /**< One-based byte column of the failure, or `0`. */
} json_error_t;

//
//
//

/**
 * @brief Parses a JSON document into an arena-owned value tree.
 *
 * @details Parses strict RFC 8259 JSON: one top-level value surrounded by
 * optional JSON whitespace (` `, `\t`, `\n`, `\r`), with no trailing
 * content. Strings must be valid UTF-8 and escapes decode to valid Unicode
 * scalar values; lone surrogates and control characters are rejected. Numbers
 * follow the JSON grammar and are stored following the rules documented on
 * \ref json_value_t. Integer tokens that fit in `i64`, or in `u64` above
 * `INT64_MAX`, keep exact integer values; all other numbers convert to the
 * nearest finite `f64`, and non-finite results are rejected. Duplicate object
 * keys are allowed and the last value wins. Invalid escape sequences,
 * malformed numbers, trailing commas, numeric tokens of 512 bytes or more,
 * and nesting deeper than 512 are rejected.
 *
 * All nodes, array backing, object backing, and decoded string bytes are
 * allocated from @c arena. No individual frees are needed and no other
 * allocator is touched. If parsing fails, the arena position is restored to
 * where it was before the call, so a rejected input leaves no allocations
 * behind.
 *
 * @note When @c err is non-`null`, it is cleared on success and filled on
 * failure. Passing `null` ignores error details. Duplicate object keys keep
 * the first key's position and the last value.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena to allocate the result from.
 * @param src The input JSON text.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return The root value, or `null` when parsing fails.
 *
 * @see \ref json_write(), \ref json_object_get(), \ref json_array_get().
 */
json_value_t *json_parse(arena_t *arena, const string *src, json_error_t *err);

//
//
//

/**
 * @brief Writes a value tree as compact JSON text into a builder.
 *
 * @details Appends the value to @c builder in compact form, with no added
 * whitespace. Strings emit the minimal escapes required by RFC 8259: `\"`,
 * `\\`, `\b`, `\f`, `\n`, `\r`, `\t`, and `\u00XX` for other control
 * bytes. Valid UTF-8 is copied through unchanged. Real numbers use the shortest
 * round-trip decimal representation, independent of locale. Non-finite reals
 * and invalid UTF-8 fail the write.
 *
 * On failure the builder is restored to its exact state before the call, so
 * no partial JSON is left behind.
 *
 * @note Objects are written in entry order. Duplicate keys cannot occur in a
 * parsed tree, so every key in @c value is unique.
 *
 * @pre
 * - @c builder must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 *
 * @param builder The builder to append to.
 * @param value The root value to write.
 *
 * @return `true` on success, or `false` on invalid UTF-8 or a non-finite real.
 *
 * @see \ref json_parse().
 */
b32 json_write(string_builder_t *builder, const json_value_t *value);

//
//
//

/**
 * @brief Looks up an object entry by key.
 *
 * @details The lookup is linear for small objects and uses a hash table once
 * an object grows past a small threshold. The key is compared by exact bytes.
 *
 * @pre
 * - @c object must be valid and cannot be `null`.
 * - @c key must be valid and cannot be `null`.
 *
 * @param object The value to look in.
 * @param key The key to find.
 *
 * @return The matching value, or `null` when @c object is not an object or
 * the key is absent.
 *
 * @see \ref json_parse(), \ref json_array_get().
 */
const json_value_t *json_object_get(const json_value_t *object,
                                    const string *key);

//
//
//

/**
 * @brief Returns an array element by index.
 *
 * @pre
 * - @c array must be valid and cannot be `null`.
 *
 * @param array The value to look in.
 * @param index The zero-based element index.
 *
 * @return The element at @c index, or `null` when @c array is not an array or
 * @c index is out of range.
 *
 * @see \ref json_parse(), \ref json_object_get().
 */
const json_value_t *json_array_get(const json_value_t *array, u64 index);

#endif // !HTILS_JSON_H
