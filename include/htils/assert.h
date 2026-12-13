#ifndef HTILS_ASSERT_H
#define HTILS_ASSERT_H

/**
 * @file assert.h
 * @brief Runtime assertion macros with file and line diagnostics.
 */

/***********************************/

#include <htils/basictypes.h>

/***********************************/

/**
 * @brief Gets the program name for assertion messages.
 *
 * @details Returns `program_invocation_short_name` on Linux, `getprogname()` on
 * macOS, the base name of the executable from `GetModuleFileNameA()` on
 * Windows, and a fixed name on any other platform. None of them needs
 * `argv[0]`.
 *
 * @return The program name, never `null`.
 *
 * @see \ref __htils_assert_fail()
 */
const cstr *htils_progname(void);

//
//
//

/**
 * @brief Terminates the program with an error message.
 *
 * @details Prints the error message to stderr, and then terminates the program
 * using <a href="https://en.cppreference.com/c/program/exit"
 * target="_blank">exit()</a>.
 *
 * @note This function should never be called directly; \ref htils_assert()
 * calls it on a failed assertion.
 *
 * @param expr_str The expression as string.
 * @param executable The executable name.
 * @param file The file name.
 * @param line The line number.
 * @param func The function name.
 *
 * @see \ref htils_assert(), <a
 * href="https://en.cppreference.com/c/program/exit" target="_blank">exit()</a>
 */
_Noreturn void __htils_assert_fail(const cstr *expr_str, const cstr *executable,
                                   const cstr *file, u32 line,
                                   const cstr *func);

//
//
//

/**
 * @brief Asserts that @c expr is true, terminating the program otherwise.
 *
 * @details On failure, calls \ref __htils_assert_fail() with the expression
 * text, the program name, and the file/line/function via `__FILE__`,
 * `__LINE__`, and `__func__`.
 *
 * @param expr The expression to assert.
 *
 * @see \ref __htils_assert_fail()
 */
#define htils_assert(expr)                                                     \
  ((expr) ? (void)0                                                            \
          : __htils_assert_fail(#expr, htils_progname(), __FILE__, __LINE__,   \
                                __func__))

#endif // !HTILS_ASSERT_H
