# include/htils/cli.h File Reference

Command-line option parser with generated long and short forms.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/darray.h>
    #include <htils/string.h>

## Data Structures

- struct cli_option

  A cli option.

- struct cli

  The cli state used during parsing.

## Typedefs

- typedef struct cli_option htils_cli_option_t

  A cli option.

- typedef struct cli htils_cli_t

  The cli state used during parsing.

## Functions

- htils_cli_t \* cli_new (arena_t \*arena, i64 argc, cstr \*\*argv, const string \*name, const string \*desc)

  Creates a new cli.

- void cli_add (htils_cli_t \*cli, const string \*name, const string \*desc, b32 requires_arg)

  Adds an option to the cli.

- i16 parse_cli (htils_cli_t \*cli)

  Parses the next cli argument.

## Detailed Description

Command-line option parser with generated long and short forms.

## Typedef Documentation

### htils_cli_option_t

`typedef struct cli_option htils_cli_option_t`

A cli option.

### htils_cli_t

`typedef struct cli htils_cli_t`

The cli state used during parsing.

## Function Documentation

### cli_add()

`void cli_add (htils_cli_t * cli, const string * name, const string * desc, b32 requires_arg)`

Adds an option to the cli.

Copies `name` and `desc` into the cli's arena, then generates two forms from `name:` the long form `--<name>`, and the short form made of `-` followed by the first letter of every word, where words are separated by `-` or `_`, consecutive separators are skipped, and a trailing separator is ignored. For example, `output-file` becomes `--output-file` and `-ot`, with `-o` also accepted as the single-letter short. The option is appended to the list printed by the cli's usage function, and `requires_arg` is recorded so parse_cli() can require an argument after it.

``` c
cli_add(cli, string_from_cstr(arena, "output-file"),
        string_from_cstr(arena, "Write output to a file"), true);
// accepts --output-file, -ot, and -o <arg>
```

> [!NOTE]
> `-h` and `--help` are handled by parse_cli() unless an option already claims `h`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cli`, `name`, and `desc` must be valid and cannot be `null`; `name` must also be non-empty and must not start with `-`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|              |                                                          |
|--------------|----------------------------------------------------------|
| cli          | The cli to add the option to.                            |
| name         | The name of the option.                                  |
| desc         | The description of the option.                           |
| requires_arg | Whether the option requires another argument afterwards. |

</div>

### cli_new()

`htils_cli_t * cli_new (arena_t * arena, i64 argc, cstr ** argv, const string * name, const string * desc)`

Creates a new cli.

Allocates a new htils_cli_t and initializes it with default values.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena`, `argv`, `name`, and `desc` must be valid and cannot be `null`.

- `argc` must be greater than 1.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                                           |
|-------|-----------------------------------------------------------|
| arena | The arena to use for allocating memory in the cli parser. |
| argc  | The number of arguments.                                  |
| argv  | The arguments.                                            |
| name  | The name of the cli.                                      |
| desc  | The description of the cli.                               |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A new htils_cli_t struct.

</div>

### parse_cli()

`i16 parse_cli (htils_cli_t * cli)`

Parses the next cli argument.

Call it in a `while` loop and switch on the returned character: the matched argument's code, '?' for an unknown argument, ':' when a required argument was missing, or ';' when an argument unexpectedly needs one.

A long argument and a whole short argument are matched first, so the multi-letter short that cli_add() generates (for example `-ot`) is accepted, and only then is a short argument read letter by letter, so `-abc` still bundles three single-letter options. A multi-letter short cannot be bundled with anything else.

`-h` and `--help` print the usage through htils_cli_t::usage and end parsing with `-1`, unless the cli already has an option that claims `h`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cli` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                   |
|-----|-------------------|
| cli | The cli to parse. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The matched argument, '?', ':', ';', or `-1` at the end of the arguments and after `--help`.

</div>
