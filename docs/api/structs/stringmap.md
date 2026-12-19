# stringmap Struct Reference

stringmap

A stringmap.

`#include <stringmap.h>`

## Data Fields

- arena_t \* arena

- stringmap_entry_t \* entries

- u64 capacity

- u64 count

- u64 dead_entries

## Detailed Description

A stringmap.

## Field Documentation

### arena

arena

stringmap

stringmap

arena

`arena_t* stringmap::arena`

The arena to allocate from.

### capacity

capacity

stringmap

stringmap

capacity

`u64 stringmap::capacity`

The capacity of the stringmap.

### count

count

stringmap

stringmap

count

`u64 stringmap::count`

The number of entries in the stringmap.

### dead_entries

dead_entries

stringmap

stringmap

dead_entries

`u64 stringmap::dead_entries`

The number of dead entries.

### entries

entries

stringmap

stringmap

entries

`stringmap_entry_t* stringmap::entries`

The entries of the stringmap.

The documentation for this struct was generated from the following file:

include/htils/stringmap.h
