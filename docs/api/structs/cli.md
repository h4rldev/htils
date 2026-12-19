# cli Struct Reference

cli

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

arena

cli

cli

arena

`arena_t* cli::arena`

The arena the cli allocates from.

### argc

argc

cli

cli

argc

`i64 cli::argc`

The number of arguments.

### argv

argv

cli

cli

argv

`cstr** cli::argv`

The arguments.

### cli_desc

cli_desc

cli

cli

cli_desc

`string* cli::cli_desc`

The description of the cli.

### cli_name

cli_name

cli

cli

cli_name

`string* cli::cli_name`

The name of the cli.

### footer

footer

cli

cli

footer

`string* cli::footer`

Printed after the options, `null` for none.

### next_char

next_char

cli

cli

next_char

`i16 cli::next_char`

The next character to parse.

### optarg

optarg

cli

cli

optarg

`cstr* cli::optarg`

The argument of the current option being parsed.

### optidx

optidx

cli

cli

optidx

`i64 cli::optidx`

The index of the current option being parsed.

### options

options

cli

cli

options

`htils_cli_option_t** cli::options`

The options of the cli.

### optopt

optopt

cli

cli

optopt

`i16 cli::optopt`

The option of the current option being parsed.

### usage

usage

cli

cli

usage

`void(* cli::usage) (struct cli *cli, cstr **argv)`

Called to print the usage.

The documentation for this struct was generated from the following file:

include/htils/cli.h
