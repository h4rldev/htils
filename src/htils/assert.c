/***********************************/

#include <stdio.h>
#include <stdlib.h>

#include <htils/assert.h>
#include <htils/basictypes.h>

/***********************************/

#if defined(__linux__)
/** Exposed by glibc without the `_GNU_SOURCE` feature test macro. */
extern char *program_invocation_short_name;
#elif defined(_WIN32)
#include <windows.h>
#endif

//
//
//

const cstr *htils_progname(void) {
#if defined(__linux__)
  return program_invocation_short_name;
#elif defined(__APPLE__)
  return getprogname();
#elif defined(_WIN32)
  static char buf[MAX_PATH];
  DWORD len = GetModuleFileNameA(null, buf, MAX_PATH);
  if (len == 0)
    return "htils";

  cstr *name = buf;
  for (DWORD i = 0; i < len; i++)
    if (buf[i] == '\\' || buf[i] == '/')
      name = buf + i + 1;

  return name;
#else
  return "htils";
#endif
}

//
//
//

_Noreturn void __htils_assert_fail(const cstr *expr_str, const cstr *executable,
                                   const cstr *file, u32 line,
                                   const cstr *func) {
  fprintf(stderr, "%s: %s:%i: %s: Assertion `%s` failed.\n", executable, file,
          line, func, expr_str);
  exit(1);
}
