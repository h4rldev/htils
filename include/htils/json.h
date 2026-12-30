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
  JSON_BIG,    /**< Exact number token outside the default number ranges. */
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
 * @brief The syntax of a parsed JSONC comment.
 */
typedef enum json_comment_kind {
  JSON_COMMENT_LINE,  /**< Line comment. */
  JSON_COMMENT_BLOCK, /**< Block comment. */
} json_comment_kind_t;

//
//
//

/**
 * @brief One parsed JSONC comment.
 *
 * @details @c text holds the bytes between the delimiters, with no trailing
 * newline for line comments.
 */
typedef struct json_comment {
  json_comment_kind_t kind; /**< The comment syntax. */
  string text;              /**< Comment body without its delimiters. */
} json_comment_t;

//
//
//

/**
 * @brief An ordered list of comments.
 *
 * @note An empty list has a `null` @c items and a @c len of `0`.
 */
typedef struct json_comment_list {
  json_comment_t *items; /**< Comments in input order, or `null` when empty. */
  u64 len;               /**< Number of comments. */
} json_comment_list_t;

//
//
//

/**
 * @brief Comments attached to a \ref json_value_t.
 *
 * @details Allocated only for values that have at least one attached comment.
 * @c leading holds comments before the value, @c trailing holds comments after
 * it, and @c inner holds comments before a container's closing delimiter. In
 * an object, comments before a key attach to that entry's value.
 */
typedef struct json_comments {
  json_comment_list_t leading;  /**< Comments before the value. */
  json_comment_list_t trailing; /**< Comments after the value. */
  json_comment_list_t inner;    /**< Comments before a close delimiter. */
} json_comments_t;

//
//
//

/**
 * @brief A JSON value with a tagged union payload.
 *
 * @details Read @c type first, then the matching member of @c as. Nodes and
 * their strings are allocated in the arena passed to \ref json_parse() or
 * \ref json_parse_jsonc(), so the tree is valid until the arena is reset or
 * freed.
 *
 * @note Numbers are stored as \ref JSON_INT for values in the signed 64-bit
 * range, \ref JSON_UINT for positive integers above `INT64_MAX` that fit in
 * 64 bits, and \ref JSON_REAL otherwise. A value outside the finite double
 * range is rejected by \ref json_parse(). \ref json_parse_big() and
 * \ref json_parse_jsonc_big() store exact number tokens outside those ranges
 * as \ref JSON_BIG instead. The @c comments member is `null` unless the value
 * came from \ref json_parse_jsonc() or \ref json_parse_jsonc_big() with
 * adjacent comments.
 */
struct json_value {
  json_type_t type;          /**< The active member of @c as. */
  json_comments_t *comments; /**< Attached comments, or `null`. */
  union {
    b32 boolean;          /**< `true` or `false` for \ref JSON_BOOL. */
    i64 integer;          /**< Value for \ref JSON_INT. */
    u64 uinteger;         /**< Value for \ref JSON_UINT. */
    f64 real;             /**< Value for \ref JSON_REAL. */
    string big;           /**< Exact token for \ref JSON_BIG. */
    string string;        /**< Text for \ref JSON_STRING. */
    json_array_t array;   /**< Elements for \ref JSON_ARRAY. */
    json_object_t object; /**< Entries for \ref JSON_OBJECT. */
  } as;                   /**< Payload selected by @c type. */
};

//
//
//

/**
 * @brief The indentation unit used by pretty output.
 */
typedef enum json_indent_kind {
  JSON_INDENT_SPACES, /**< Indent with spaces. */
  JSON_INDENT_TABS,   /**< Indent with one tab per level. */
} json_indent_kind_t;

//
//
//

/**
 * @brief The line ending used by pretty output.
 */
typedef enum json_newline_kind {
  JSON_NEWLINE_LF,   /**< Emit `\n`. */
  JSON_NEWLINE_CRLF, /**< Emit `\r\n`. */
} json_newline_kind_t;

//
//
//

/**
 * @brief The spacing after a key's colon in pretty output.
 */
typedef enum json_colon_style {
  JSON_COLON_SPACE, /**< Emit `": "` after a key. */
  JSON_COLON_TIGHT, /**< Emit `":"` with no space after a key. */
} json_colon_style_t;

//
//
//

/**
 * @brief Formatting options for \ref json_write_opts().
 *
 * @details A zero-initialized struct writes compact strict JSON, the same as
 * \ref json_write(). Set @c pretty to enable newlines and indentation, and
 * @c jsonc to emit attached comments. When @c pretty is true, the zero values
 * of the other fields select two-space indentation, LF line endings, `": "`
 * key/value spacing, and no trailing newline.
 *
 * @note @c indent_kind, @c indent_width, @c newline, and @c colon_style are
 * ignored while @c pretty is false, except that @c newline selects the line
 * ending for @c trailing_newline.
 */
typedef struct json_write_options {
  b32 pretty; /**< Enable newlines and indentation; false writes compact. */
  b32 jsonc;  /**< Emit attached JSONC comments. */
  json_indent_kind_t indent_kind; /**< Indentation unit per level. */
  u32 indent_width; /**< Spaces per level, or `0` for two; ignored for tabs. */
  json_newline_kind_t newline;    /**< Line ending for pretty output. */
  json_colon_style_t colon_style; /**< Spacing after a key's colon. */
  b32 trailing_newline; /**< Append one newline after the root value. */
} json_write_options_t;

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
 * @brief Parses strict JSON with exact big-number preservation.
 *
 * @details Behaves like \ref json_parse(), except integer tokens outside the
 * \ref JSON_INT and \ref JSON_UINT ranges and fractional or exponent tokens
 * whose `f64` value is non-finite become \ref JSON_BIG. A \ref JSON_BIG value
 * stores the validated token bytes unchanged in @c as.big, including its sign
 * and exponent. Numbers that fit the normal integer or finite real types keep
 * their usual types. The numeric token length cap and all other parsing rules
 * and error semantics are unchanged.
 *
 * All allocations come from @c arena and are rolled back on failure, as with
 * \ref json_parse().
 *
 * @note @c err behaves exactly as in \ref json_parse(). The \ref JSON_BIG tag
 * is only produced by this function and \ref json_parse_jsonc_big().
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
 * @see \ref json_parse(), \ref json_parse_jsonc_big(), \ref json_write().
 */
json_value_t *json_parse_big(arena_t *arena, const string *src,
                             json_error_t *err);

//
//
//

/**
 * @brief Parses a JSONC document into an arena-owned value tree.
 *
 * @details Accepts everything \ref json_parse() accepts, plus `//` line
 * comments, non-nested C-style block comments, and single-quoted strings.
 * Single-quoted strings allow literal double quotes and decode `\"` and
 * `\'`; double-quoted strings allow literal single quotes. Comments may appear
 * wherever JSON whitespace may appear. Trailing commas, malformed comments,
 * and invalid escapes remain errors.
 *
 * Comments are attached to values as documented on \ref json_comments_t.
 * Values without adjacent comments have a `null` @c comments member. All
 * allocations are rolled back when parsing fails, as with \ref json_parse().
 *
 * @note @c err behaves exactly as in \ref json_parse(). Unterminated block
 * comments report the error at the opening delimiter.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena to allocate the result from.
 * @param src The input JSONC text.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return The root value, or `null` when parsing fails.
 *
 * @return The root value, or `null` when parsing fails.
 *
 * @see \ref json_parse(), \ref json_parse_jsonc_big(), \ref json_write_jsonc().
 */
json_value_t *json_parse_jsonc(arena_t *arena, const string *src,
                               json_error_t *err);

//
//
//

/**
 * @brief Parses JSONC with exact big-number preservation.
 *
 * @details Accepts everything \ref json_parse_jsonc() accepts, with the
 * big-number rules of \ref json_parse_big(). Comments attach to \ref JSON_BIG
 * values exactly as they do to other values.
 *
 * @note @c err behaves exactly as in \ref json_parse().
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena to allocate the result from.
 * @param src The input JSONC text.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return The root value, or `null` when parsing fails.
 *
 * @see \ref json_parse_jsonc(), \ref json_parse_big(), \ref json_write_jsonc().
 */
json_value_t *json_parse_jsonc_big(arena_t *arena, const string *src,
                                   json_error_t *err);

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
 * round-trip decimal representation, independent of locale. \ref JSON_BIG
 * values are validated against the JSON number grammar and copied verbatim.
 * Non-finite reals, invalid big-number tokens, and invalid UTF-8 fail the
 * write. Attached JSONC comments are ignored.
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
 * @return `true` on success, or `false` on invalid UTF-8, a non-finite real,
 * or an invalid big-number token.
 *
 * @see \ref json_parse(), \ref json_write_jsonc(), \ref json_write_opts().
 */
b32 json_write(string_builder_t *builder, const json_value_t *value);

//
//
//

/**
 * @brief Writes a value tree as compact JSONC text with comments.
 *
 * @details Emits the same compact representation as \ref json_write(), with
 * attached leading, trailing, and container-inner comments emitted at their
 * positions. Line comments are followed by a newline; block comments are
 * emitted inline. Comments must not contain a newline in a line comment or a
 * closing block delimiter in a block comment. Strings are always double-quoted
 * and escaped as in
 * \ref json_write(), regardless of the input quote style.
 *
 * On failure the builder is restored to its exact state before the call, so
 * no partial output is left behind.
 *
 * @note A tree from \ref json_parse() has no comments and writes exactly as
 * \ref json_write() does.
 *
 * @pre
 * - @c builder must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 *
 * @param builder The builder to append to.
 * @param value The root value to write.
 *
 * @return `true` on success, or `false` on invalid UTF-8, a non-finite real,
 * an invalid big-number token, or an invalid comment body.
 *
 * @see \ref json_write(), \ref json_parse_jsonc(), \ref json_write_opts().
 */
b32 json_write_jsonc(string_builder_t *builder, const json_value_t *value);

//
//
//

/**
 * @brief Writes a value tree with explicit formatting options.
 *
 * @details Appends the value to @c builder using @c options. A `null`
 * @c options, or a zero-initialized struct, writes compact strict JSON
 * exactly as \ref json_write() does. With @c pretty set, containers with
 * entries put each entry on its own indented line, close delimiters return to
 * their container's indentation, and empty containers stay inline. With
 * @c jsonc set, attached comments are emitted as in \ref json_write_jsonc().
 * In pretty mode, line comments use the configured newline sequence and
 * entries continue on the next line at the current indentation.
 *
 * Non-finite reals, invalid big-number tokens, invalid UTF-8, and invalid
 * comment bodies fail the write, and the builder is restored to its exact
 * state before the call.
 *
 * @note Default compact writes keep the fast path of \ref json_write(); the
 * formatting checks are skipped when @c pretty is false.
 *
 * @pre
 * - @c builder must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 * - @c options may be `null` for compact strict JSON.
 *
 * @param builder The builder to append to.
 * @param value The root value to write.
 * @param options Formatting options, or `null` for compact defaults.
 *
 * @return `true` on success, or `false` on invalid UTF-8, a non-finite real,
 * an invalid big-number token, or an invalid comment body.
 *
 * @see \ref json_write(), \ref json_write_jsonc().
 */
b32 json_write_opts(string_builder_t *builder, const json_value_t *value,
                    const json_write_options_t *options);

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
