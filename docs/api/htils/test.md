# include/htils/test.h File Reference

include/htils/test.h

Minimal test framework with colored pass and fail lines.

    #include <stdio.h>
    #include <htils/arena.h>
    #include <htils/basictypes.h>

## Macros

- \#define COLOR_GREEN   "\x1b\[32m"

- \#define COLOR_CYAN   "\x1b\[36m"

- \#define COLOR_RED   "\x1b\[31m"

- \#define COLOR_RESET   "\x1b\[0m"

- \#define HTILS_TEST_ASSERT(cond, msg)

  Fails the test with `msg` when `cond` is false.

- \#define HTILS_TEST_FMT(value)

- \#define HTILS_TEST_ASSERT_EQ_MSG(actual, expected, msg)

  Fails the test when two values differ, printing both and `msg`.

- \#define HTILS_TEST_ASSERT_EQ(actual, expected)

  Fails the test when two values differ, printing both.

- \#define HTILS_TEST(name)

  Declares a test.

- \#define HTILS_TEST_RUN(name)

  Runs a declared test.

- \#define HTILS_TEST_RESULT()

  Handles the test results.

- \#define HTILS_TEST_PASS   null

  Return value for a passing test.

- \#define HTILS_TEST_SKIP   "@"

  Return value for a skipped test.

## Functions

- static const cstr \* htils_test_fail (const cstr \*file, i32 line, const cstr \*msg)

  Reports a failed assertion and returns its message.

## Detailed Description

Minimal test framework with colored pass and fail lines.

## Macro Definition Documentation

### COLOR_CYAN

COLOR_CYAN

test.h

test.h

COLOR_CYAN

`#define COLOR_CYAN "\x1b[36m"`

### COLOR_GREEN

COLOR_GREEN

test.h

test.h

COLOR_GREEN

`#define COLOR_GREEN "\x1b[32m"`

### COLOR_RED

COLOR_RED

test.h

test.h

COLOR_RED

`#define COLOR_RED "\x1b[31m"`

### COLOR_RESET

COLOR_RESET

test.h

test.h

COLOR_RESET

`#define COLOR_RESET "\x1b[0m"`

### HTILS_TEST

HTILS_TEST

test.h

test.h

HTILS_TEST

`#define HTILS_TEST( name)`

<div data-wrapper="1" role="strong">

Value:

</div>

    static const cstr *htils_test_##name(arena_t *arena)

Declares a test.

Expands to a `static` function `htils_test_<name>` taking an arena and returning its result (HTILS_TEST_PASS, or a failure message).

### HTILS_TEST_ASSERT

HTILS_TEST_ASSERT

test.h

test.h

HTILS_TEST_ASSERT

`#define HTILS_TEST_ASSERT( cond, msg)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      if (!(cond))                                                               \
        return htils_test_fail(__FILE__, __LINE__, (msg));                       \
    } while (0)

Fails the test with `msg` when `cond` is false.

### HTILS_TEST_ASSERT_EQ

HTILS_TEST_ASSERT_EQ

test.h

test.h

HTILS_TEST_ASSERT_EQ

`#define HTILS_TEST_ASSERT_EQ( actual, expected)`

<div data-wrapper="1" role="strong">

Value:

</div>

    HTILS_TEST_ASSERT_EQ_MSG(actual, expected, null)

Fails the test when two values differ, printing both.

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                            |
|----------|--------------------------------------------|
| actual   | The value produced by the code under test. |
| expected | The value it should equal.                 |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

HTILS_TEST_ASSERT_EQ_MSG()

</div>

### HTILS_TEST_ASSERT_EQ_MSG

HTILS_TEST_ASSERT_EQ_MSG

test.h

test.h

HTILS_TEST_ASSERT_EQ_MSG

`#define HTILS_TEST_ASSERT_EQ_MSG( actual, expected, msg)`

<div data-wrapper="1" role="strong">

Value:

</div>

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

Fails the test when two values differ, printing both and `msg`.

Compares with `==`, which suits scalars and pointers. The expected and actual values are printed with their own format, taken from their compile time type.

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                                    |
|----------|----------------------------------------------------|
| actual   | The value produced by the code under test.         |
| expected | The value it should equal.                         |
| msg      | A message appended to the printed values, or null. |

</div>

### HTILS_TEST_FMT

HTILS_TEST_FMT

test.h

test.h

HTILS_TEST_FMT

`#define HTILS_TEST_FMT( value)`

<div data-wrapper="1" role="strong">

Value:

</div>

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

### HTILS_TEST_PASS

HTILS_TEST_PASS

test.h

test.h

HTILS_TEST_PASS

`#define HTILS_TEST_PASS null`

Return value for a passing test.

### HTILS_TEST_RESULT

HTILS_TEST_RESULT

test.h

test.h

HTILS_TEST_RESULT

`#define HTILS_TEST_RESULT( )`

<div data-wrapper="1" role="strong">

Value:

</div>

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

Handles the test results.

Prints the totals and returns 0 when every test passed, or 1 when any failed.

### HTILS_TEST_RUN

HTILS_TEST_RUN

test.h

test.h

HTILS_TEST_RUN

`#define HTILS_TEST_RUN( name)`

<div data-wrapper="1" role="strong">

Value:

</div>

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

Runs a declared test.

Runs `name` in a fresh temporary arena, printing PASS, FAIL, or SKIPPED. Expects the surrounding runner to have `arena`, `test_count`, `skips`, and `failures` in scope, and is meant to be paired with HTILS_TEST_RESULT().

### HTILS_TEST_SKIP

HTILS_TEST_SKIP

test.h

test.h

HTILS_TEST_SKIP

`#define HTILS_TEST_SKIP "@"`

Return value for a skipped test.

## Function Documentation

### htils_test_fail()

htils_test_fail

test.h

test.h

htils_test_fail

`const cstr * htils_test_fail (const cstr * file, i32 line, const cstr * msg)[inline], [static]`

Reports a failed assertion and returns its message.

Writes one `FAIL` line naming `file` and `line` to `stderr`, then returns `msg` so the test function can return it as its result.

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                   |
|------|-----------------------------------|
| file | The source file of the assertion. |
| line | The line of the assertion.        |
| msg  | The failure message.              |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

`msg`, unchanged.

</div>
