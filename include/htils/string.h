#ifndef HTILS_STRING_H
#define HTILS_STRING_H

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>

/***********************************/

/** Helper macro for printing strings. */
#define print_string ".*s"
/** Helper macro that works with \ref print_string. */
#define print_string_arg(string) (int)(string)->len, (cstr *)(string)->base

/**
 * @brief A \ref string.
 */
typedef struct _string {
  u8 *base; /**< The base of the \ref string. */
  u64 len;  /**< The length of the \ref string. */
} string;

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
 * does).
 *
 * @pre
 * - @c str must be valid and cannot be `null`.
 * - @c str must not be empty.
 *
 * @param str The \ref string to convert.
 *
 * @return A pointer to the \ref cstr.
 *
 * @see \ref string, \ref cstr
 */
cstr *string_to_cstr(const string *str);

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
 * @pre
 * - @c arena, @c dest, and @c src must be valid and cannot be `null`.
 * - @c dest and @c src must not be empty.
 * - @c len must be greater than 0.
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
 * @pre
 * - @c first and @c second must be valid and cannot be `null`.
 * - @c first and @c second must not be empty.
 * - @c len must be greater than 0.
 *
 * @param first The first \ref string to compare.
 * @param second The second \ref string to compare.
 * @param len The number of bytes to compare.
 *
 * @return True if the bytes are equal, false if they are not.
 */
b32 stringcmpb(const string *first, const string *second, const u64 len);

//
//
//

/**
 * @brief Splits a \ref string by a delimiter.
 *
 * @details Splits @c src on every @c delim byte and stores each piece in
 * @c darray as a \ref string. Runs of delimiters are skipped, so empty pieces
 * are never stored.
 *
 * @pre
 * - @c src, @c darray, and @c arena must be valid and cannot be `null`.
 * - @c src must not be empty.
 * - @c delim must be greater than 0.
 *
 * @param src The \ref string to split.
 * @param delim The delimiter to split by.
 * @param darray The dynamic array to store the split \ref string in.
 * @param arena The \ref arena to allocate the dynamic array from.
 *
 * @return The number of \ref string stored in @c darray.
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

#define HTILS_STR(base) string_from_cstr(arena, base)

#endif // !HTILS_STRING_H
