# dir_entry Struct Reference

dir_entry

One entry returned by list_dir().

`#include <path.h>`

## Data Fields

- string \* name

- b32 is_dir

## Detailed Description

One entry returned by list_dir().

The name has no path prefix, and a separate flag carries the type, so a caller does not have to check the filesystem again to tell files and directories apart.

## Field Documentation

### is_dir

is_dir

dir_entry

dir_entry

is_dir

`b32 dir_entry::is_dir`

True when the entry is a directory.

### name

name

dir_entry

dir_entry

name

`string* dir_entry::name`

The entry name, with no path prefix.

The documentation for this struct was generated from the following file:

include/htils/path.h
