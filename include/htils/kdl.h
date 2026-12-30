#ifndef HTILS_KDL_H
#define HTILS_KDL_H

/**
 * @file kdl.h
 * @brief Strict KDL v2 parsing, validation, and writing.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>
#include <htils/string_builder.h>

/***********************************/

typedef struct kdl_parser kdl_parser_t;
typedef struct kdl_writer kdl_writer_t;

//
//
//

/**
 * @brief Details for a failed KDL operation.
 *
 * @details On success these fields are cleared to `null` and `0`. On failure
 * @c message points at static ASCII text and @c offset, @c line, and @c column
 * locate the failing byte in the text being parsed. @c line and @c column are
 * one-based and @c column counts bytes since the last newline. When a rewrite
 * hook changes the source, locations refer to the rewritten text.
 *
 * @note A null @c message means success. Passing a null error pointer to any
 * KDL function ignores error details.
 */
typedef struct kdl_error {
  const cstr *message; /**< Static ASCII reason, or `null` on success. */
  u64 offset;          /**< Byte offset of the failure in the parsed text. */
  u32 line;            /**< One-based line of the failure, or `0`. */
  u32 column;          /**< One-based byte column of the failure, or `0`. */
} kdl_error_t;

//
//
//

/**
 * @brief Rewrites source before parsing or validation.
 *
 * @details The hook runs once before scanning. Returning a string with the
 * same base and length as @c src borrows the input with no copy. Otherwise
 * @c out must point at bytes allocated from @c arena. Returning `false` stops
 * the operation and forwards the hook's @c kdl_error_t.
 *
 * @pre
 * - @c user may be any pointer.
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c out cannot be `null`.
 * - @c err may be `null`.
 *
 * @param user Opaque caller data from the parse options.
 * @param arena The arena for an allocated rewrite, or `null` for borrowing.
 * @param src The original source text.
 * @param out Receives the source to scan.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return `true` on success, or `false` with @c err filled on failure.
 *
 * @see \ref kdl_parse_options_t, \ref kdl_parser_init(), \ref kdl_validate().
 */
typedef b32 (*kdl_rewrite_fn)(void *user, arena_t *arena, const string *src,
                              string *out, kdl_error_t *err);

//
//
//

/**
 * @brief Options for \ref kdl_parser_init() and \ref kdl_validate().
 *
 * @details A zero-initialized struct selects strict KDL v2 with a nesting cap
 * of 512 and no rewrite. A null options pointer behaves like a zero struct.
 */
typedef struct kdl_parse_options {
  u32 max_depth;          /**< Child nesting cap; `0` uses the default 512. */
  kdl_rewrite_fn rewrite; /**< Optional source rewrite, or `null`. */
  void *rewrite_user;     /**< Passed through to @c rewrite. */
} kdl_parse_options_t;

//
//
//

/**
 * @brief The kind of a parser event.
 */
typedef enum kdl_event_type {
  KDL_EVENT_EOF,        /**< End of document. */
  KDL_EVENT_START_NODE, /**< A node opened; arguments and properties follow. */
  KDL_EVENT_END_NODE,   /**< The matching node closed. */
  KDL_EVENT_ARGUMENT,   /**< A positional argument. */
  KDL_EVENT_PROPERTY,   /**< A named property. */
} kdl_event_type_t;

//
//
//

/**
 * @brief The kind of a parsed value.
 *
 * @details Keyword numbers `#inf`, `#-inf`, and `#nan`, integers outside the
 * `i64` and `u64` ranges, and reals outside finite `f64` are preserved as
 * \ref KDL_VALUE_BIG with the exact source token in @c as.text.
 */
typedef enum kdl_value_type {
  KDL_VALUE_NULL, /**< `#null`. */
  KDL_VALUE_BOOL, /**< `#true` or `#false`. */
  KDL_VALUE_INT,  /**< Signed integer in @c as.integer. */
  KDL_VALUE_UINT, /**< Unsigned integer above `INT64_MAX` in @c as.uinteger. */
  KDL_VALUE_REAL, /**< Finite real in @c as.real. */
  KDL_VALUE_BIG,  /**< Exact out-of-range number token in @c as.text. */
  KDL_VALUE_STRING, /**< Decoded string in @c as.text. */
} kdl_value_type_t;

//
//
//

/**
 * @brief One parsed KDL value with an optional type annotation.
 *
 * @details Read @c type first, then the matching member of @c as. @c annotation
 * is the decoded annotation without parentheses, or a zero-length string when
 * absent. String bytes are owned by the parser's scratch arena and remain valid
 * only until the next \ref kdl_parser_next() call.
 */
typedef struct kdl_value {
  kdl_value_type_t type; /**< The active member of @c as. */
  string annotation;     /**< Decoded type annotation, or empty. */
  union {
    b32 boolean;          /**< Payload for \ref KDL_VALUE_BOOL. */
    i64 integer;          /**< Payload for \ref KDL_VALUE_INT. */
    u64 unsigned_integer; /**< Payload for \ref KDL_VALUE_UINT. */
    f64 real;             /**< Payload for \ref KDL_VALUE_REAL. */
    string text;          /**< Payload for \ref KDL_VALUE_STRING or BIG. */
  } as;                   /**< Payload selected by @c type. */
} kdl_value_t;

//
//
//

/**
 * @brief One pull-parser event.
 *
 * @details Read @c type first, then the matching member of @c as. Child blocks
 * produce nested \ref KDL_EVENT_START_NODE and \ref KDL_EVENT_END_NODE pairs
 * without separate child begin or end events. All decoded strings are owned by
 * the parser's scratch arena and remain valid only until the next
 * \ref kdl_parser_next() call.
 */
typedef struct kdl_event {
  kdl_event_type_t type; /**< The active member of @c as. */
  union {
    struct {
      string name;       /**< Decoded node name. */
      string annotation; /**< Decoded node type annotation, or empty. */
    } node;              /**< Payload for \ref KDL_EVENT_START_NODE. */
    struct {
      string name;        /**< Decoded property name. */
      kdl_value_t value;  /**< Property value. */
    } property;           /**< Payload for \ref KDL_EVENT_PROPERTY. */
    kdl_value_t argument; /**< Payload for \ref KDL_EVENT_ARGUMENT. */
  } as;                   /**< Payload selected by @c type. */
} kdl_event_t;

//
//
//

/**
 * @brief Options for \ref kdl_writer_init().
 *
 * @details A zero-initialized struct writes canonical strict KDL v2 with
 * four-space indentation, bare names where legal, minimal escaping, LF
 * newlines, and no trailing newline. A null options pointer behaves like a
 * zero struct.
 */
typedef struct kdl_write_options {
  u32 indent;           /**< Spaces per nesting level; `0` uses four. */
  b32 quote_all_names;  /**< Quote every node and property name. */
  b32 ascii_only;       /**< Escape non-ASCII characters in strings. */
  b32 trailing_newline; /**< Append one newline after the last node. */
} kdl_write_options_t;

//
//
//

/**
 * @brief Creates a KDL pull parser.
 *
 * @details Runs the optional rewrite hook once and prepares a parser over the
 * resulting bytes. Parser state and rewritten bytes come from @c arena; the
 * original source is borrowed and must outlive the parser. Decoded event
 * strings come from @c scratch, which is cleared on every
 * \ref kdl_parser_next() call and must be dedicated to this parser. Common
 * tokens without escapes point directly into the source.
 *
 * @note Returns `null` only when the rewrite hook fails or returns an invalid
 * source. Grammar errors are reported by \ref kdl_parser_next(). A null
 * @c options pointer selects strict KDL v2 with the default depth cap.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c scratch must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c options may be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena for parser state and rewritten bytes.
 * @param scratch The dedicated arena for decoded event strings.
 * @param src The input KDL source.
 * @param options Optional parse options, or `null`.
 * @param err Optional destination for hook failure details, or `null`.
 *
 * @return A new parser, or `null` when initialization fails.
 *
 * @see \ref kdl_parser_next(), \ref kdl_validate().
 */
kdl_parser_t *kdl_parser_init(arena_t *arena, arena_t *scratch,
                              const string *src,
                              const kdl_parse_options_t *options,
                              kdl_error_t *err);

//
//
//

/**
 * @brief Advances a parser to the next event.
 *
 * @details Clears the scratch arena before decoding the next event. On success
 * @c event receives the next event and @c err is cleared. At the end of the
 * document @c event has type \ref KDL_EVENT_EOF. On the first syntax error this
 * returns `false` with @c err filled; later calls return `false` without
 * reading further input.
 *
 * @note Event string bytes are valid only until the next call. Passing a null
 * @c err ignores error details. Calling repeatedly after EOF returns EOF.
 *
 * @pre
 * - @c parser must be valid and cannot be `null`.
 * - @c event cannot be `null`.
 * - @c err may be `null`.
 *
 * @param parser The parser to advance.
 * @param event Receives the next event.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return `true` with an event, or `false` on a syntax error.
 *
 * @see \ref kdl_parser_init(), \ref kdl_event_t.
 */
b32 kdl_parser_next(kdl_parser_t *parser, kdl_event_t *event, kdl_error_t *err);

//
//
//

/**
 * @brief Validates a KDL document without building values.
 *
 * @details Runs the same grammar, rewrite hook, depth cap, and numeric limits
 * as the parser, but emits no events and stores no decoded strings. Decoded
 * multiline strings use only transient local or temporary storage. Without a
 * hook no arena allocation survives the call; with a hook, rewritten bytes are
 * allocated inside a temporary arena mark and rolled back before returning.
 *
 * @note On success @c err is cleared; on failure it receives the first error.
 * A null @c options pointer selects strict KDL v2 with the default depth cap.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c options may be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena for temporary allocations during validation.
 * @param src The input KDL source.
 * @param options Optional parse options, or `null`.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return `true` when the whole document is valid, otherwise `false`.
 *
 * @see \ref kdl_parser_init(), \ref kdl_parser_next().
 */
b32 kdl_validate(arena_t *arena, const string *src,
                 const kdl_parse_options_t *options, kdl_error_t *err);

//
//
//

/**
 * @brief Creates a streaming KDL writer.
 *
 * @details The writer appends to @c builder. On the first failure it restores
 * @c builder to its exact contents and position before the first emit, marks
 * the writer failed, and makes every later call return `false`. Output is
 * strict KDL v2 and round-trips through the parser and validator.
 *
 * @note A null @c options pointer selects canonical defaults. The writer
 * retains the builder and its arena; both must outlive the writer.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c builder must be valid and cannot be `null`.
 * - @c options may be `null`.
 *
 * @param arena The arena for writer state.
 * @param builder The builder receiving KDL output.
 * @param options Optional write options, or `null`.
 *
 * @return A new writer.
 *
 * @see \ref kdl_writer_emit_node(), \ref kdl_writer_finish().
 */
kdl_writer_t *kdl_writer_init(arena_t *arena, string_builder_t *builder,
                              const kdl_write_options_t *options);

//
//
//

/**
 * @brief Starts a new node at the current nesting level.
 *
 * @details Finishes the previous node's header if one is open, emits its
 * indentation, and writes the node annotation and name. @c annotation is
 * omitted when empty. A null annotation is treated as empty.
 *
 * @pre
 * - @c writer must be valid and cannot be `null`.
 * - @c name must be valid and cannot be `null`.
 * - @c annotation may be `null`.
 *
 * @param writer The writer state.
 * @param name The node name.
 * @param annotation Optional node annotation without parentheses, or `null`.
 *
 * @return `true` on success, or `false` on failure.
 *
 * @see \ref kdl_writer_emit_arg(), \ref kdl_writer_begin_children().
 */
b32 kdl_writer_emit_node(kdl_writer_t *writer, const string *name,
                         const string *annotation);

//
//
//

/**
 * @brief Emits an argument for the current node.
 *
 * @details Requires an open node header. Fails after children have opened or
 * when the value is invalid.
 *
 * @pre
 * - @c writer must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 *
 * @param writer The writer state.
 * @param value The argument value to emit.
 *
 * @return `true` on success, or `false` on failure.
 *
 * @see \ref kdl_writer_emit_property(), \ref kdl_writer_emit_node().
 */
b32 kdl_writer_emit_arg(kdl_writer_t *writer, const kdl_value_t *value);

//
//
//

/**
 * @brief Emits a property for the current node.
 *
 * @details Requires an open node header. The property name uses bare or quoted
 * syntax according to the options and validity rules.
 *
 * @pre
 * - @c writer must be valid and cannot be `null`.
 * - @c name must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 *
 * @param writer The writer state.
 * @param name The property name.
 * @param value The property value to emit.
 *
 * @return `true` on success, or `false` on failure.
 *
 * @see \ref kdl_writer_emit_arg(), \ref kdl_writer_emit_node().
 */
b32 kdl_writer_emit_property(kdl_writer_t *writer, const string *name,
                             const kdl_value_t *value);

//
//
//

/**
 * @brief Opens a child block for the current node.
 *
 * @details Finishes the current node header and increases the nesting level.
 * Child nodes are then emitted with \ref kdl_writer_emit_node(). The block
 * must be closed with \ref kdl_writer_end_children().
 *
 * @pre @c writer must be valid and cannot be `null`.
 *
 * @param writer The writer state.
 *
 * @return `true` on success, or `false` on failure.
 *
 * @see \ref kdl_writer_end_children(), \ref kdl_writer_finish().
 */
b32 kdl_writer_begin_children(kdl_writer_t *writer);

//
//
//

/**
 * @brief Closes the innermost child block.
 *
 * @details Finishes the last child node if its header is still open, then
 * writes the closing brace at the parent's indentation.
 *
 * @pre @c writer must be valid and cannot be `null`.
 *
 * @param writer The writer state.
 *
 * @return `true` on success, or `false` when no child block is open or after
 * an earlier failure.
 *
 * @see \ref kdl_writer_begin_children(), \ref kdl_writer_finish().
 */
b32 kdl_writer_end_children(kdl_writer_t *writer);

//
//
//

/**
 * @brief Finishes the document.
 *
 * @details Requires every child block to be closed and the writer to be in a
 * valid top-level state. Optionally appends one final newline. The writer must
 * not be used to emit more nodes after a successful finish.
 *
 * @pre @c writer must be valid and cannot be `null`.
 *
 * @param writer The writer state.
 *
 * @return `true` on success, or `false` on an invalid state or earlier failure.
 *
 * @see \ref kdl_writer_init(), \ref kdl_writer_emit_node().
 */
b32 kdl_writer_finish(kdl_writer_t *writer);

#endif // !HTILS_KDL_H
