# cli_option Struct Reference

cli_option

A cli option.

`#include <cli.h>`

## Data Fields

- string \* name

- string \* desc

- string \* cli_short

- string \* cli_long

- u8 cli_short_short

- b32 has_arg

## Detailed Description

A cli option.

## Field Documentation

### cli_long

cli_long

cli_option

cli_option

cli_long

`string* cli_option::cli_long`

The long cli arg of the option.

### cli_short

cli_short

cli_option

cli_option

cli_short

`string* cli_option::cli_short`

The short cli arg of the option.

### cli_short_short

cli_short_short

cli_option

cli_option

cli_short_short

`u8 cli_option::cli_short_short`

The short short cli arg of the option.

### desc

desc

cli_option

cli_option

desc

`string* cli_option::desc`

The description of the option.

### has_arg

has_arg

cli_option

cli_option

has_arg

`b32 cli_option::has_arg`

Whether the option has another argument.

### name

name

cli_option

cli_option

name

`string* cli_option::name`

The name of the option.

The documentation for this struct was generated from the following file:

include/htils/cli.h
