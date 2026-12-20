# arena_stats_t Struct Reference

A snapshot of an arena's memory usage.

`#include <arena.h>`

## Data Fields

- u64 reserved

- u64 committed

- u64 used

- u64 peak

## Detailed Description

A snapshot of an arena's memory usage.

All sizes are in bytes. `reserved` and `used` exclude the arena header, while `committed` includes it. The fields are read one at a time, so a snapshot taken while another thread allocates is consistent per field but not across fields.

**See also**

arena_get_stats()

## Field Documentation

### committed

`u64 arena_stats_t::committed`

The bytes currently committed, header included.

### peak

`u64 arena_stats_t::peak`

The largest used size since creation.

### reserved

`u64 arena_stats_t::reserved`

The usable reserve size, header excluded.

### used

`u64 arena_stats_t::used`

The bytes currently handed out, header excluded.

The documentation for this struct was generated from the following file:

include/htils/arena.h
