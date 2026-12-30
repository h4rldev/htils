#ifndef HTILS_TEST_H
#define HTILS_TEST_H

/**
 * @file test.h
 * @brief Minimal test framework with colored pass and fail lines.
 */

/***********************************/

#include <stdio.h>
#include <stdlib.h>

#include <htils/arena.h>
#include <htils/basictypes.h>

/***********************************/

/** @internal */
#define COLOR_GREEN "\x1b[32m"

/** @internal */
#define COLOR_CYAN "\x1b[36m"

/** @internal */
#define COLOR_RED "\x1b[31m"

/** @internal */
#define COLOR_RESET "\x1b[0m"

//
//
//

/**
 * @brief Reports a failed assertion and returns its message.
 *
 * @details Writes one `FAIL` line naming @p file and @p line to `stderr`, then
 * returns @p msg so the test function can return it as its result.
 *
 * @param file The source file of the assertion.
 * @param line The line of the assertion.
 * @param msg The failure message.
 * @return @p msg, unchanged.
 */
static inline const cstr *htils_test_fail(const cstr *file, i32 line,
                                          const cstr *msg) {
  fprintf(stderr, "   %sFAIL%s: %s:%d: %s\n", COLOR_RED, COLOR_RESET, file,
          line, msg);
  return msg;
}

//
//
//

/** @brief Fails the test with @c msg when @c cond is false. */
#define HTILS_TEST_ASSERT(cond, msg)                                           \
  do {                                                                         \
    if (!(cond))                                                               \
      return htils_test_fail(__FILE__, __LINE__, (msg));                       \
  } while (0)

//
//
//

/** @internal */
#define HTILS_TEST_FMT(value)                                                  \
  _Generic((value),                                                            \
      _Bool: "%d",                                                             \
      char: "%c",                                                              \
      signed char: "%hhd",                                                     \
      unsigned char: "%hhu",                                                   \
      short: "%hd",                                                            \
      unsigned short: "%hu",                                                   \
      int: "%d",                                                               \
      unsigned int: "%u",                                                      \
      long: "%ld",                                                             \
      unsigned long: "%lu",                                                    \
      long long: "%lld",                                                       \
      unsigned long long: "%llu",                                              \
      float: "%g",                                                             \
      double: "%g",                                                            \
      const char *: "%s",                                                      \
      default: "%p")

//
//
//

/**
 * @brief Fails the test when two values differ, printing both and @p msg.
 *
 * @details Compares with `==`, which suits scalars and pointers. The expected
 * and actual values are printed with their own format, taken from their
 * compile time type.
 *
 * @param actual The value produced by the code under test.
 * @param expected The value it should equal.
 * @param msg A message appended to the printed values, or \ref null.
 */
#define HTILS_TEST_ASSERT_EQ_MSG(actual, expected, msg)                        \
  do {                                                                         \
    __typeof__((actual)) _eq_actual = (actual);                                \
    __typeof__((expected)) _eq_expected = (expected);                          \
    const cstr *_eq_msg = (msg);                                               \
    if (!(_eq_actual == _eq_expected)) {                                       \
      static _Thread_local char _eq_want[96];                                  \
      static _Thread_local char _eq_got[96];                                   \
      static _Thread_local char _eq_text[256];                                 \
      snprintf(_eq_want, sizeof(_eq_want), HTILS_TEST_FMT(_eq_expected),       \
               _eq_expected);                                                  \
      snprintf(_eq_got, sizeof(_eq_got), HTILS_TEST_FMT(_eq_actual),           \
               _eq_actual);                                                    \
      snprintf(_eq_text, sizeof(_eq_text), "expected %s, got %s%s%s",          \
               _eq_want, _eq_got, _eq_msg ? ": " : "",                         \
               _eq_msg ? _eq_msg : "");                                        \
      return htils_test_fail(__FILE__, __LINE__, _eq_text);                    \
    }                                                                          \
  } while (0)

//
//
//

/**
 * @brief Fails the test when two values differ, printing both.
 *
 * @param actual The value produced by the code under test.
 * @param expected The value it should equal.
 * @see \ref HTILS_TEST_ASSERT_EQ_MSG()
 */
#define HTILS_TEST_ASSERT_EQ(actual, expected)                                 \
  HTILS_TEST_ASSERT_EQ_MSG(actual, expected, null)

//
//
//

/**
 * @brief Declares a test.
 *
 * @details Expands to a `static` function `htils_test_<name>` taking an
 * \ref arena and returning its result (\ref HTILS_TEST_PASS, or a failure
 * message).
 */
#define HTILS_TEST(name) static const cstr *htils_test_##name(arena_t *arena)

//
//
//

/**
 * @brief Runs a declared test.
 *
 * @details Runs @c name in a fresh temporary arena, printing PASS, FAIL, or
 * SKIPPED. Expects the surrounding runner to have @c arena, @c test_count,
 * @c skips, and @c failures in scope, and is meant to be paired with
 * \ref HTILS_TEST_RESULT().
 */
#define HTILS_TEST_RUN(name)                                                   \
  do {                                                                         \
    test_count++;                                                              \
    if (arena == null) {                                                       \
      fprintf(stderr, "No arena found, did you forget to initialize one?\n");  \
      exit(1);                                                                 \
    }                                                                          \
                                                                               \
    temp_arena_t temp_arena = temp_arena_new(arena);                           \
    fprintf(stderr, "Running test: %s...\n", #name);                           \
    const cstr *result = htils_test_##name(temp_arena.arena);                  \
    temp_arena_free(temp_arena);                                               \
                                                                               \
    if (!result)                                                               \
      fprintf(stderr, "   %sPASS%s: %s\n", COLOR_GREEN, COLOR_RESET, #name);   \
    else if (result[0] == '@') {                                               \
      fprintf(stderr, "   %sSKIPPED%s: %s\n", COLOR_CYAN, COLOR_RESET, #name); \
      skips++;                                                                 \
    } else                                                                     \
      (failures)++;                                                            \
  } while (0)

//
//
//

/**
 * @brief Handles the test results.
 *
 * @details Prints the totals and returns 0 when every test passed, or 1 when
 * any failed.
 */
#define HTILS_TEST_RESULT()                                                    \
  do {                                                                         \
    if (failures > 0) {                                                        \
      fprintf(stderr, "\n%u Tests %sFAILED%s.\n", failures, COLOR_RED,         \
              COLOR_RESET);                                                    \
      fprintf(stderr, "%sSKIPPED%s %u tests.\n", COLOR_CYAN, COLOR_RESET,      \
              skips);                                                          \
      return 1;                                                                \
    }                                                                          \
                                                                               \
    fprintf(stderr, "\nAll %u tests %sPASSED%s.\n", test_count, COLOR_GREEN,   \
            COLOR_RESET);                                                      \
    fprintf(stderr, "%sSKIPPED%s %u tests.\n", COLOR_CYAN, COLOR_RESET,        \
            skips);                                                            \
    return 0;                                                                  \
  } while (0)

//
//
//

/** @brief Return value for a passing test. */
#define HTILS_TEST_PASS null

//
//
//

/** @brief Return value for a skipped test. */
#define HTILS_TEST_SKIP "@"

#endif // !HTILS_TEST_H
