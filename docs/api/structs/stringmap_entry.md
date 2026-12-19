# stringmap_entry Struct Reference

A stringmap entry.

`#include <stringmap.h>`

## Data Fields

- string \* key

- void \* value

- u64 vsize

- enum stringmap_entry_state state

## Detailed Description

A stringmap entry.

## Field Documentation

### key

`string* stringmap_entry::key`

The key of the entry.

### state

`enum stringmap_entry_state stringmap_entry::state`

The state of the entry.

### value

`void* stringmap_entry::value`

The value of the entry.

### vsize

`u64 stringmap_entry::vsize`

The size of the value.

The documentation for this struct was generated from the following file:

include/htils/stringmap.h
