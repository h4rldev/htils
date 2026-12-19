# include/htils/dotenv.h File Reference

include/htils/dotenv.h

`.env` file parsing into the process environment.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Functions

- i32 htils_dotenv_load (arena_t \*arena, const string \*path)

  Loads environment variables from a `.env` file.

## Detailed Description

`.env` file parsing into the process environment.

## Function Documentation

### htils_dotenv_load()

htils_dotenv_load

dotenv.h

dotenv.h

htils_dotenv_load

`i32 htils_dotenv_load (arena_t * arena, const string * path)`

Loads environment variables from a `.env` file.

Parses `KEY=VALUE` lines, with an optional lowercase `export` prefix, and sets each as a process environment variable with `setenv()` (overwriting). Values expand `$VAR`, `${VAR}`, and `${VAR:-default}` references from the process environment, except inside single quotes; `\$` escapes a literal `$`. `path` may be the `.env` file itself, or a directory containing one, in which case the first `.env` found is used.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `path` and `arena` must be valid and cannot be `null`.

- `path` must exist.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                                    |
|-------|----------------------------------------------------|
| arena | The arena to allocate from.                        |
| path  | The `.env` file, or a directory to search for one. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The number of variables loaded, or -1 on failure.

</div>
