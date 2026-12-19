# include/htils/assert.h File Reference

include/htils/assert.h

Runtime assertion macros with file and line diagnostics.

    #include <htils/basictypes.h>

## Macros

- \#define htils_assert(expr)

  Asserts that `expr` is true, terminating the program otherwise.

## Functions

- const cstr \* htils_progname (void)

  Gets the program name for assertion messages.

- \_Noreturn void \_\_htils_assert_fail (const cstr \*expr_str, const cstr \*executable, const cstr \*file, u32 line, const cstr \*func)

  Terminates the program with an error message.

## Detailed Description

Runtime assertion macros with file and line diagnostics.

## Macro Definition Documentation

### htils_assert

htils_assert

assert.h

assert.h

htils_assert

`#define htils_assert( expr)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((expr) ? (void)0                                                            \
            : __htils_assert_fail(#expr, htils_progname(), __FILE__, __LINE__,   \
                                  __func__))

Asserts that `expr` is true, terminating the program otherwise.

On failure, calls \_\_htils_assert_fail() with the expression text, the program name, and the file/line/function via `__FILE__`, `__LINE__`, and `__func__`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                           |
|------|---------------------------|
| expr | The expression to assert. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

\_\_htils_assert_fail()

</div>

## Function Documentation

### \_\_htils_assert_fail()

\_\_htils_assert_fail

assert.h

assert.h

\_\_htils_assert_fail

`_Noreturn void __htils_assert_fail (const cstr * expr_str, const cstr * executable, const cstr * file, u32 line, const cstr * func)`

Terminates the program with an error message.

Prints the error message to stderr, and then terminates the program using exit().

> [!NOTE]
> This function should never be called directly; htils_assert() calls it on a failed assertion.

<div class="formalpara">

<div class="title">

Parameters

</div>

|            |                           |
|------------|---------------------------|
| expr_str   | The expression as string. |
| executable | The executable name.      |
| file       | The file name.            |
| line       | The line number.          |
| func       | The function name.        |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_assert(), exit()

</div>

### htils_progname()

htils_progname

assert.h

assert.h

htils_progname

`const cstr * htils_progname (void )`

Gets the program name for assertion messages.

Returns `program_invocation_short_name` on Linux, `getprogname()` on macOS, the base name of the executable from `GetModuleFileNameA()` on Windows, and a fixed name on any other platform. None of them needs `argv[0]`.

<div class="formalpara">

<div class="title">

Returns

</div>

The program name, never `null`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

\_\_htils_assert_fail()

</div>
