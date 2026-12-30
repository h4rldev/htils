# kdl_parse_options Struct Reference

Options for kdl_parser_init() and kdl_validate().

`#include <kdl.h>`

## Data Fields

- u32 max_depth

- kdl_rewrite_fn rewrite

- void \* rewrite_user

## Detailed Description

Options for kdl_parser_init() and kdl_validate().

A zero-initialized struct selects strict KDL v2 with a nesting cap of 512 and no rewrite. A null options pointer behaves like a zero struct.

## Field Documentation

### max_depth

`u32 kdl_parse_options::max_depth`

Child nesting cap; `0` uses the default 512.

### rewrite

`kdl_rewrite_fn kdl_parse_options::rewrite`

Optional source rewrite, or `null`.

### rewrite_user

`void* kdl_parse_options::rewrite_user`

Passed through to `rewrite`.

The documentation for this struct was generated from the following file:

include/htils/kdl.h
