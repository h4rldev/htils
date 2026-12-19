# cli Struct Reference

The cli state used during parsing.

`#include <cli.h>`

## Data Fields

- i64 argc

- cstr \*\* argv

- string \* cli_name

- string \* cli_desc

- string \* footer

- htils_cli_option_t \*\* options

- arena_t \* arena

- void(\* usage )(struct cli \*cli, cstr \*\*argv)

- i64 optidx

- i16 next_char

- cstr \* optarg

- i16 optopt

## Detailed Description

The cli state used during parsing.

## Field Documentation

### arena

`arena_t* cli::arena`

The arena the cli allocates from.

### argc

`i64 cli::argc`

The number of arguments.

### argv

`cstr** cli::argv`

The arguments.

### cli_desc

`string* cli::cli_desc`

The description of the cli.

### cli_name

`string* cli::cli_name`

The name of the cli.

### footer

`string* cli::footer`

Printed after the options, `null` for none.

### next_char

`i16 cli::next_char`

The next character to parse.

### optarg

`cstr* cli::optarg`

The argument of the current option being parsed.

### optidx

`i64 cli::optidx`

The index of the current option being parsed.

### options

`htils_cli_option_t** cli::options`

The options of the cli.

### optopt

`i16 cli::optopt`

The option of the current option being parsed.

### usage

`void(* cli::usage) (struct cli *cli, cstr **argv)`

Called to print the usage.

The documentation for this struct was generated from the following file:

include/htils/cli.h
