# include/htils.h File Reference

Umbrella header that includes the whole library.

    #include <htils/basictypes.h>

## Detailed Description

Umbrella header that includes the whole library.

Define selector macros before including this header. `HTILS_USE_ALL` includes every public header, `HTILS_USE_MUSTHAVES` includes arena, assert, darray, and string, and each other module has a `HTILS_USE_<MODULE>` selector. `HTILS_NO_TYPES` suppresses `basictypes.h`.

> [!NOTE]
> With `HTILS_USE_ALL`, the thread and worker headers are included only in a thread-safe build (`HTILS_THREAD_SAFE`). Defining `HTILS_USE_THREAD` or `HTILS_USE_WORKER` directly in a non-thread-safe build is an error.
