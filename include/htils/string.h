#ifndef HTILS_STRING_H
#define HTILS_STRING_H

/**
 * @file string.h
 * @brief Arena-owned strings with slicing and manipulation helpers.
 */

/***********************************/

#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>

/***********************************/

/** Helper macro for printing strings. */
#define print_string ".*s"
/** Helper macro that works with \ref print_string. */
#define print_string_arg(string) (int)(string)->len, (cstr *)(string)->base

//
//
//

/**
 * @brief A \ref string.
 */
typedef struct _string {
  u8 *base; /**< The base of the \ref string. */
  u64 len;  /**< The length of the \ref string. */
} string;

//
//
//

/**
 * @brief A non-owning view of a \ref string.
 *
 * @details Shares \ref string's layout (a `base` and `len`) but is not owned by
 * an arena; use it to pass string contents around without allocating.
 */
typedef string string_slice;

#ifdef USE_NULLABLE_TYPES
typedef string string_nullable_t;
#endif

//
//
//

/**
 * @brief Creates a new \ref string.
 *
 * @details Allocates a \ref string header and its backing buffer with \ref
 * arena_alloc(). The contents are left uninitialized.
 *
 * @note Reserves one spare byte at @c base[len] for \ref string_to_cstr().
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c len must be greater than 0.
 *
 * @param arena The \ref arena to allocate from.
 * @param len The length for the \ref string.
 *
 * @return A pointer to the new \ref string.
 *
 * @see \ref arena_alloc()
 */
string *string_new(arena_t *arena, const u64 len);

//
//
//

/**
 * @brief Creates a \ref string from a C-string.
 *
 * @details Copies @c base into a new \ref string, measuring it with <a
 * href="https://en.cppreference.com/w/c/string/byte/strlen"
 * target="_blank">strlen()</a>.
 *
 * @code{.c}
 * arena_t *arena = arena_new(GiB(1), MiB(1));
 * string *greeting = string_from_cstr(arena, "hello");
 * string_concat(arena, greeting, string_from_cstr(arena, " world"));
 * printf("%" print_string "\n", print_string_arg(greeting));
 * arena_free(arena);
 * @endcode
 *
 * @pre
 * - @c arena and @c base must be valid and cannot be `null`.
 * - @c base must not be empty.
 *
 * @param arena The \ref arena to allocate from.
 * @param base The C-string to create the \ref string from.
 *
 * @return A pointer to the new \ref string.
 *
 * @see \ref string_new(), <a
 * href="https://en.cppreference.com/w/c/string/byte/strlen"
 * target="_blank">strlen()</a>.
 */
string *string_from_cstr(arena_t *arena, const cstr *base);

//
//
//

/**
 * @brief Creates a \ref string_slice from a C-string.
 *
 * @details Wraps @c base and @c len as a value instead of a pointer, so no
 * arena allocation is needed.
 *
 * @pre
 * - @c base must be valid and cannot be `null`.
 * - @c len must be greater than 0.
 *
 * @param base The C-string to create the \ref string_slice from.
 * @param len The length of the C-string.
 *
 * @return A \ref string_slice.
 */
string_slice string_slice_from_cstr(u8 *base, u64 len);

//
//
//

/**
 * @brief Creates a \ref string_slice from a \ref string.
 *
 * @details Wraps the @c base and @c len of @c str as a value instead of a
 * pointer, so no arena allocation is needed.
 *
 * @pre @c str must be valid and cannot be `null`.
 *
 * @param str The \ref string to create the \ref string_slice from.
 *
 * @return A \ref string_slice.
 */
string_slice string_slice_from_string(string *str);

//
//
//

/**
 * @brief Converts a \ref string to a \ref cstr.
 *
 * @details Casts @c str's base and writes `'\0'` at @c str->len first.
 *
 * @note Null-terminates in place, writing to the string's buffer. A
 * \ref string_slice must have a spare byte at @c len (a full \ref string
 * does). Use \ref string_dup_to_cstr() when the string may be a slice.
 *
 * @pre
 * - @c str must be valid and cannot be `null`.
 * - @c str must not be empty.
 *
 * @param str The \ref string to convert.
 *
 * @return A pointer to the \ref cstr.
 *
 * @see \ref string, \ref cstr, \ref string_dup_to_cstr()
 */
cstr *string_to_cstr(const string *str);

//
//
//

/**
 * @brief Copies a \ref string into a null-terminated \ref cstr in @c arena.
 *
 * @details Allocates @c from->len plus one byte in @c arena, copies the
 * contents into it, and writes `'\0'` after the last byte. The source is never
 * written, so a \ref string_slice in the middle of a parent string stays
 * intact.
 *
 * @note The buffer is arena-owned and is never freed individually. Prefer it
 * over \ref string_to_cstr() whenever the \ref string may be a
 * \ref string_slice.
 *
 * @pre
 * - @c arena and @c from must be valid and cannot be `null`.
 * - @c from must not be empty.
 *
 * @param arena The \ref arena to allocate from.
 * @param from The \ref string to copy.
 *
 * @return A pointer to the null-terminated copy.
 *
 * @see \ref string_to_cstr(), \ref string_dup()
 */
cstr *string_dup_to_cstr(arena_t *arena, const string *from);

//
//
//

/**
 * @brief Duplicates @c from to a new \ref string.
 *
 * @details Allocates a new \ref string with \ref string_new(), and copies the
 * contents to it.
 *
 * @pre
 * - @c arena and @c from must be valid and cannot be `null`.
 * - @c from must not be empty.
 *
 * @param arena The \ref arena to allocate from.
 * @param from The \ref string to duplicate.
 *
 * @return A pointer to the new \ref string.
 *
 * @see \ref string_new()
 */
string *string_dup(arena_t *arena, const string *from);

//
//
//

/**
 * @brief Concatenates @c src to @c dest.
 *
 * @details Allocates a buffer for the whole of @c dest plus @c src, copies both
 * in, and updates @c dest in place to point at it. The previous buffer is left
 * to the arena.
 *
 * @pre
 * - @c arena, @c dest, and @c src must be valid and cannot be `null`.
 * - @c dest and @c src must not be empty.
 *
 * @param arena The \ref arena to allocate the new \ref string from.
 * @param dest The \ref string to append to.
 * @param src The \ref string to concatenate to @c dest.
 *
 * @return The length of the new \ref string for verification purposes.
 *
 * @see \ref string, \ref arena, \ref arena_alloc()
 */
u64 string_concat(arena_t *arena, string *dest, const string *src);

//
//
//

/**
 * @brief Concatenates @c len bytes of @c src to @c dest.
 *
 * @details Like \ref string_concat(), but appends only the first @c len bytes
 * of @c src.
 *
 * @code{.c}
 * string *dest = string_from_cstr(arena, "hello");
 * string *src = string_from_cstr(arena, "world");
 *
 * string_concatb(arena, dest, src, 3);
 * // dest is "hellowor"
 * @endcode
 *
 * @pre
 * - @c arena, @c dest, and @c src must be valid and cannot be `null`.
 * - @c dest and @c src must not be empty.
 * - @c len must be greater than 0 and no greater than @c src->len.
 *
 * @param arena The \ref arena to allocate the new \ref string from.
 * @param dest The \ref string to append to.
 * @param src The \ref string to concatenate to @c dest.
 * @param len The number of bytes to concatenate.
 *
 * @return The length of the new \ref string for verification purposes.
 *
 * @see \ref string, \ref arena, \ref arena_alloc()
 */
u64 string_concatb(arena_t *arena, string *dest, const string *src,
                   const u64 len);

//
//
//

/**
 * @brief Concatenates a formatted \ref cstr to a \ref string.
 *
 * @details Formats @c fmt with the variadic arguments using <a
 * href="https://en.cppreference.com/w/c/io/vfprintf"
 * target="_blank">vsnprintf()</a>, then appends the result to @c dest.
 *
 * @pre
 * - @c arena, @c dest, and @c fmt must be valid and cannot be `null`.
 * - @c dest must not be empty.
 *
 * @param arena The \ref arena to allocate the new \ref string from.
 * @param dest The \ref string to append to.
 * @param fmt The format \ref cstr to append to @c dest.
 * @param ... The variadic arguments for @c fmt.
 *
 * @return The length of the new \ref string for verification purposes.
 *
 * @see \ref string, \ref arena, \ref arena_alloc()
 */
u64 string_concatf(arena_t *arena, string *dest, const cstr *fmt, ...);

//
//
//

/**
 * @brief Compares two \ref string for equality.
 *
 * @details Compares their lengths and bases with <a
 * href="https://en.cppreference.com/w/c/string/byte/memcmp"
 * target="_blank">memcmp()</a>.
 *
 * @pre
 * - @c first and @c second must be valid and cannot be `null`.
 * - @c first and @c second must not be empty.
 *
 * @param first The first \ref string to compare.
 * @param second The second \ref string to compare.
 *
 * @return True if equal, false if not.
 *
 * @see \ref string, <a
 * href="https://en.cppreference.com/w/c/string/byte/memcmp"
 * target="_blank">memcmp()</a>
 */
b32 stringcmp(const string *first, const string *second);

//
//
//

/**
 * @brief Compares @c len bytes of each \ref string.
 *
 * @details Compares the first @c len bytes of @c first and @c second to check
 * if they are equal.
 *
 * @code{.c}
 * string *a = string_from_cstr(arena, "hello");
 * string *b = string_from_cstr(arena, "help");
 *
 * stringcmpb(a, b, 3); // true, "hel" vs "hel"
 * stringcmpb(a, b, 4); // false, "hell" vs "help"
 * @endcode
 *
 * @pre
 * - @c first and @c second must be valid and cannot be `null`.
 * - @c first and @c second must not be empty.
 * - @c len must be greater than 0 and no greater than the shorter of @c
 * first->len and @c second->len.
 *
 * @param first The first \ref string to compare.
 * @param second The second \ref string to compare.
 * @param len The number of bytes to compare.
 *
 * @return True if the bytes are equal, false if they are not.
 *
 * @see \ref stringcmp(), \ref stringcmpl()
 */
b32 stringcmpb(const string *first, const string *second, const u64 len);

//
//
//

/**
 * @brief Compares two \ref string lexicographically.
 *
 * @details Compares byte by byte over the shorter length with <a
 * href="https://en.cppreference.com/w/c/string/byte/memcmp"
 * target="_blank">memcmp()</a>, then falls back to the lengths, so a prefix
 * sorts before the longer \ref string.
 *
 * @note Unlike \ref stringcmp(), this orders strings rather than testing
 * equality, and it accepts empty strings.
 *
 * @pre @c first and @c second must be valid and cannot be `null`.
 *
 * @param first The first \ref string to compare.
 * @param second The second \ref string to compare.
 *
 * @return A negative value when @c first sorts before @c second, zero when they
 * are equal, and a positive value otherwise.
 *
 * @see \ref stringcmp()
 */
i32 stringcmpl(const string *first, const string *second);

//
//
//

/**
 * @brief Splits a \ref string by a delimiter.
 *
 * @details Splits @c src on every @c delim byte and appends each non-empty
 * piece to @c *darray as a new \ref string allocated from @c arena. Runs of
 * delimiters are skipped, so empty pieces are never stored; existing elements
 * of @c *darray are kept.
 *
 * @code{.c}
 * string **parts = {0};
 * da_new(arena, parts, 4);
 *
 * string *line = string_from_cstr(arena, "one,two,,three");
 * u64 count = string_split(line, ',', &parts, arena);
 * // count == 3, da_len(parts) == 3, parts[2] is "three"
 * @endcode
 *
 * @pre
 * - @c src, @c darray, and @c arena must be valid and cannot be `null`.
 * - @c *darray must be non-null and initialized with \ref da_new().
 * - @c src must not be empty.
 * - @c delim must be greater than 0.
 *
 * @param src The \ref string to split.
 * @param delim The delimiter to split by.
 * @param darray Pointer to the initialized dynamic array to append the split
 * \ref string to.
 * @param arena The \ref arena to allocate the split pieces and array growth
 * from.
 *
 * @return The number of new \ref string elements appended to @c *darray, not
 * the array's total length.
 *
 * @see \ref da_new(), \ref da_append(), \ref string_join()
 */
u64 string_split(string *src, u8 delim, string ***darray, arena_t *arena);

//
//
//

/**
 * @brief Trims whitespace from the start and end of a \ref string.
 *
 * @details Moves @c str's base forward past leading whitespace, then shortens
 * @c len past trailing whitespace.
 *
 * @note If @c str is all whitespace, @c len becomes 0 and @c base points one
 * past the original end.
 *
 * @code{.c}
 * string *s = string_from_cstr(arena, "  hi ");
 * string_trim(s);
 * // s is "hi", len == 2
 * @endcode
 *
 * @pre
 * - @c str must be valid and cannot be `null`.
 * - @c str must not be empty.
 *
 * @param str The \ref string to trim.
 */
void string_trim(string *str);

//
//
//

/**
 * @brief Trims whitespace from the start of a \ref string.
 *
 * @details Moves @c str's base forward past leading whitespace and shortens
 * @c len by the same amount.
 *
 * @note If @c str is all whitespace, @c len becomes 0 and @c base points one
 * past the original end.
 *
 * @pre
 * - @c str must be valid and cannot be `null`.
 * - @c str must not be empty.
 *
 * @param str The \ref string to trim.
 */
void string_trim_left(string *str);

//
//
//

/**
 * @brief Trims whitespace from the end of a \ref string.
 *
 * @details Shortens @c str's len past trailing whitespace.
 *
 * @note If @c str is all whitespace, @c len becomes 0; @c base is unchanged.
 *
 * @pre
 * - @c str must be valid and cannot be `null`.
 * - @c str must not be empty.
 *
 * @param str The \ref string to trim.
 */
void string_trim_right(string *str);

//
//
//

/**
 * @brief Finds the first occurrence of a byte in a \ref string.
 *
 * @details Scans @c haystack from the start for @c needle.
 *
 * @pre
 * - @c haystack must be valid and cannot be `null`.
 * - @c haystack must not be empty.
 * - @c needle must be greater than 0.
 *
 * @param haystack The \ref string to search in.
 * @param needle The byte to search for.
 *
 * @return The index of the first occurrence of @c needle, or -1 if it is not
 * found.
 */
i64 string_findc(string *haystack, u8 needle);

//
//
//

/**
 * @brief Finds the first occurrence of a \ref string in another \ref string.
 *
 * @details Scans @c haystack for the whole of @c needle, and returns -1 when
 * @c needle is longer than @c haystack.
 *
 * @pre
 * - @c haystack and @c needle must be valid and cannot be `null`.
 * - @c haystack and @c needle must not be empty.
 *
 * @param haystack The \ref string to search in.
 * @param needle The \ref string to search for.
 *
 * @return The index of the first occurrence of @c needle, or -1 if it is not
 * found.
 */
i64 string_find_sstr(string *haystack, string *needle);

//
//
//

/**
 * @brief Replaces every occurrence of @c from in @c str with @c to.
 *
 * @details Counts the matches, allocates the final buffer once, and copies the
 * untouched spans and @c to into it. @c str is repointed at the new buffer, so
 * @c from may alias @c str's old buffer.
 *
 * @note A \ref string cannot be empty, so @c to cannot be used to delete text.
 *
 * @pre
 * - @c arena and @c str must be valid and cannot be `null`.
 * - @c str, @c from, and @c to must not be empty.
 *
 * @param arena The \ref arena to allocate the new buffer from.
 * @param str The \ref string to rewrite in place.
 * @param from The \ref string to look for.
 * @param to The \ref string to put in its place.
 *
 * @return The new length of @c str.
 *
 * @see \ref string_concat(), \ref string_find_sstr()
 */
u64 string_replace(arena_t *arena, string *str, const string *from,
                   const string *to);

//
//
//

/**
 * @brief Joins a dynamic array of \ref string with a separator.
 *
 * @details Measures @c parts and @c sep once, allocates the result with
 * \ref string_new(), then copies each part with @c sep in between.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c parts and @c sep must be valid and cannot be `null`.
 * - @c parts must have at least one element, and every element and @c sep must
 *   not be empty.
 *
 * @param arena The \ref arena to allocate the new \ref string from.
 * @param parts The \ref string pointers to join, as built by \ref
 * string_split().
 * @param sep The separator between parts.
 *
 * @return The joined \ref string.
 *
 * @see \ref string_split(), \ref string_concat()
 */
string *string_join(arena_t *arena, string **parts, const string *sep);

//
//
//

/**
 * @brief Converts the ASCII letters of a \ref string to lower case.
 *
 * @details Changes only `A`-`Z`, in place. Bytes at or above 128 are left
 * alone, and no locale is consulted.
 *
 * @pre @c str must be valid and cannot be `null`.
 *
 * @param str The \ref string to convert.
 *
 * @see \ref string_to_upper()
 */
void string_to_lower(string *str);

//
//
//

/**
 * @brief Converts the ASCII letters of a \ref string to upper case.
 *
 * @details Changes only `a`-`z`, in place. Bytes at or above 128 are left
 * alone, and no locale is consulted.
 *
 * @pre @c str must be valid and cannot be `null`.
 *
 * @param str The \ref string to convert.
 *
 * @see \ref string_to_lower()
 */
void string_to_upper(string *str);

//
//
//

/**
 * @brief Creates a \ref string from a C-string using the local @c arena.
 *
 * @details Expands to `string_from_cstr(arena, base)`, so a variable named
 * @c arena of type \ref arena_t must be in scope at the expansion point.
 *
 * @code{.c}
 * arena_t *arena = arena_new(MiB(1), KiB(64));
 * string *greeting = HTILS_STR("hello");
 *
 * printf("%" print_string "\n", print_string_arg(greeting));
 * arena_free(arena);
 * @endcode
 *
 * @pre @c base must be valid and cannot be `null`, and must not be empty.
 *
 * @param base The C-string literal or `cstr` to convert.
 *
 * @return A pointer to the new \ref string.
 *
 * @see \ref string_from_cstr()
 */
#define HTILS_STR(base) string_from_cstr(arena, base)

//
//
//

/**
 * @brief Creates a \ref string_slice from a C-string.
 *
 * @details Measures @c base with <a
 * href="https://en.cppreference.com/w/c/string/byte/strlen"
 * target="_blank">strlen()</a> and wraps it as a value with
 * \ref string_slice_from_cstr(). No arena allocation is needed.
 *
 * @note @c base is evaluated twice, once for the pointer and once by
 * `strlen()`. Do not pass an expression with side effects.
 *
 * @code{.c}
 * string_slice greeting = HTILS_STR_SLICE("hello");
 *
 * printf("%.*s\n", (int)greeting.len, (cstr *)greeting.base);
 * @endcode
 *
 * @pre @c base must be valid and cannot be `null`, and must not be empty.
 *
 * @param base The C-string literal or `cstr` to view.
 *
 * @return A \ref string_slice over @c base.
 *
 * @see \ref string_slice_from_cstr(), \ref HTILS_STR()
 */
#define HTILS_STR_SLICE(base)                                                  \
  string_slice_from_cstr((u8 *)(base), (u64)strlen(base))

#endif // !HTILS_STRING_H
