#ifndef HTILS_BASICTYPES_H
#define HTILS_BASICTYPES_H

/**
 * @file basictypes.h
 * @brief Fixed-width integer, boolean, and string type aliases.
 */

/***********************************/

#include <stddef.h>
#include <stdint.h>

/***********************************/

/** Alias of uint8_t for better naming conventions. */
typedef uint8_t u8;

/** Alias of uint16_t for better naming conventions. */
typedef uint16_t u16;

/** Alias of uint32_t for better naming conventions. */
typedef uint32_t u32;

/** Alias of uint64_t for better naming conventions. */
typedef uint64_t u64;

/** Alias of int8_t for better naming conventions. */
typedef int8_t i8;

/** Alias of int16_t for better naming conventions. */
typedef int16_t i16;

/** Alias of int32_t for better naming conventions. */
typedef int32_t i32;

/** Alias of int64_t for better naming conventions. */
typedef int64_t i64;

/** Alias of float for better naming conventions. */
typedef float f32;

/** Alias of double for better naming conventions. */
typedef double f64;

/** Boolean, stored as a 32-bit int (cheaper to pass/return than \c _Bool). */
typedef u32 b32;

/** Defines true as 1. */
#ifndef true
#define true (1)
#endif

/** Defines false as 0. */
#ifndef false
#define false (0)
#endif

/** Borrow thread_local from threads.h without using threads.h */
#ifndef thread_local
#define thread_local _Thread_local
#endif

/**
 * @brief Type-inferring declaration specifier.
 *
 * @details `__auto_type` on GCC and Clang, `__typeof__` on MSVC, which has no
 * `__auto_type`.
 */
#if defined(_MSC_VER) && !defined(__clang__)
#define htils_auto __typeof__
#else
#define htils_auto __auto_type
#endif

/**
 * @brief Alignment of the strictest fundamental type.
 *
 * @details `_Alignof(max_align_t)` where the C library exposes it (GCC and
 * Clang). MSVC's C mode has no `max_align_t`, so `_Alignof(long double)` stands
 * in, the strictest fundamental alignment there.
 */
#if defined(_MSC_VER)
#define HTILS_ALIGNMENT (_Alignof(long double))
#else
#define HTILS_ALIGNMENT (_Alignof(max_align_t))
#endif

/** Make NULL lower-case. */
#define null NULL

/** Character; htils' char alias. */
typedef char cstr;

/** Unsigned character; htils' unsigned char alias. */
typedef unsigned char ucstr;

/** Aliases that mark a value as nullable by name when \c USE_NULLABLE_TYPES is
 * defined. */
#ifdef USE_NULLABLE_TYPES
typedef cstr cstr_nullable;
typedef ucstr ucstr_nullable;
#endif

#endif // !HTILS_BASICTYPES_H
