#ifndef HTILS_STRING_BUILDER_H
#define HTILS_STRING_BUILDER_H

/**
 * @file string_builder.h
 * @brief Amortized string building from parts.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief A growable buffer for building a string out of parts.
 *
 * @details Keeps the current contents in @c str and the number of bytes its
 * buffer can hold in @c cap. Appends write in place while the capacity lasts,
 * and the buffer doubles when it does not, so a sequence of appends costs one
 * copy per growth instead of one copy per append.
 *
 * The buffer belongs to the arena and is never freed, and a growth abandons the
 * old buffer rather than moving it.
 *
 * @note @c str is a valid \ref string at every point, with `str->len` holding
 * the bytes appended so far. It is empty after \ref sb_new() and until the
 * first append, and many functions that take a \ref string assert non-empty
 * input, so check `str->len` before passing it to them.
 */
typedef struct string_builder {
  arena_t *arena; /**< The arena the builder allocates from. */
  string *str;    /**< The string built so far. */
  u64 cap;        /**< The number of content bytes `str->base` can hold. */
} string_builder_t;

//
//
//

/**
 * @brief Creates a new string builder.
 *
 * @details Allocates the builder and a first buffer of @c cap content bytes.
 * The growth policy doubles the capacity from there, so @c cap should be a
 * reasonable guess at the final size rather than `1`.
 *
 * @pre @c arena must be valid and cannot be `null`, and @c cap must be greater
 * than `0`.
 *
 * @param arena The arena to allocate from.
 * @param cap The initial capacity in content bytes.
 *
 * @return A new \ref string_builder_t with an empty non-`null` @c str.
 *
 * @see \ref sb_append(), \ref sb_append_cstr(), \ref sb_appendf().
 */
string_builder_t *sb_new(arena_t *arena, u64 cap);

//
//
//

/**
 * @brief Appends a string to the builder.
 *
 * @details Copies @c src after the current contents, growing the buffer first
 * when the remaining capacity is too small. Appending the builder's own @c str
 * duplicates the current contents.
 *
 * @pre @c builder and @c src must be valid and cannot be `null`; @c src must
 * also be non-empty.
 *
 * @param builder The builder to append to.
 * @param src The string to append.
 *
 * @return The new length of @c builder->str.
 *
 * @see \ref sb_new(), \ref string_concat().
 */
u64 sb_append(string_builder_t *builder, const string *src);

//
//
//

/**
 * @brief Appends a NUL-terminated string to the builder.
 *
 * @details Measures @c src with `strlen()`, grows the buffer when the current
 * contents plus the new length do not fit, and copies @c src directly after
 * the current contents.
 *
 * @pre @c builder and @c src must be valid and cannot be `null`; @c src must
 * also be non-empty.
 *
 * @param builder The builder to append to.
 * @param src The C string to append.
 *
 * @return The new length of @c builder->str.
 *
 * @see \ref sb_append(), \ref sb_appendf().
 */
u64 sb_append_cstr(string_builder_t *builder, const cstr *src);

//
//
//

/**
 * @brief Appends formatted output to the builder.
 *
 * @details Measures the result with `vsnprintf(NULL, 0, ...)`, grows once when
 * needed, then writes it directly at the end of the buffer, so the format is
 * evaluated twice but never copied.
 *
 * @note An empty result, such as `"%s"` with `""`, writes nothing and leaves
 * the length unchanged.
 *
 * @pre @c builder and @c fmt must be valid and cannot be `null`.
 *
 * @param builder The builder to append to.
 * @param fmt The `printf` style format string.
 * @param ... The arguments for @c fmt.
 *
 * @return The new length of @c builder->str.
 *
 * @see \ref sb_append(), \ref string_concatf().
 */
u64 sb_appendf(string_builder_t *builder, const cstr *fmt, ...);

#endif // !HTILS_STRING_BUILDER_H
