# include/htils/dotenv.h File Reference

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

`i32 htils_dotenv_load (arena_t * arena, const string * path)`

Loads environment variables from a `.env` file.

Reads `path` and sets each parsed `KEY=VALUE` as a process environment variable, overwriting any existing value with `setenv()` (or `_putenv_s()` on Windows). Keys are trimmed and converted to upper case, so `api_key=secret` sets `API_KEY`. Blank lines, lines starting with `#` or `;`, and lines without a non-empty key before `=` are skipped; an optional lowercase `export` followed by whitespace is stripped first.

Values are trimmed, one matching pair of surrounding single or double quotes is removed, and unquoted or double-quoted values expand `$VAR`, `${VAR}`, and `${VAR:-default}` from the process environment (`getenv()`), including variables set earlier in the same file. Single-quoted values are literal; otherwise `\$` escapes a dollar sign, malformed references stay literal, and environment values are not expanded again. An unset reference expands to empty; `${VAR:-default}` uses its default when the variable is unset or empty.

`path` is parsed directly when its basename is `.env` or it has an extension. Otherwise it is treated as a directory, searched depth first for the first file whose name ends in `.env`. If no `.env` file is found, or the file is empty, the function returns 0.

> [!NOTE]
> A line with an empty value, such as `KEY=`, counts as loaded and sets the variable to an empty string on Linux and macOS. On Windows, `_putenv_s()` removes the variable instead.

``` c
arena_t *arena = arena_new(MiB(1), KiB(64));
i32 loaded = htils_dotenv_load(arena, HTILS_STR("./.env"));
if (loaded < 0)
  fprintf(stderr, "failed to load .env\n");

arena_free(arena);
```

**Precondition**

- `arena` and `path` must be valid and cannot be `null`.

- `path` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.                        |
| path  | The `.env` file, or a directory to search for one. |

**Returns**

The number of variables loaded, 0 when no `.env` file is found or the file is empty, or -1 when `path` does not exist or setting a variable fails.

**See also**

read_file(), string_split(), string_builder_t.

