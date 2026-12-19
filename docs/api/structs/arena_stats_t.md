# arena_stats_t Struct Reference

arena_stats_t

A snapshot of an arena's memory usage.

`#include <arena.h>`

## Data Fields

- u64 reserved

- u64 committed

- u64 used

- u64 peak

## Detailed Description

A snapshot of an arena's memory usage.

All sizes are in bytes. `committed` includes the arena header, `used` does not. The fields are read one at a time, so a snapshot taken while another thread allocates is consistent per field but not across fields.

<div class="formalpara">

<div class="title">

See also

</div>

arena_get_stats()

</div>

## Field Documentation

### committed

committed

arena_stats_t

arena_stats_t

committed

`u64 arena_stats_t::committed`

The bytes currently committed, header included.

### peak

peak

arena_stats_t

arena_stats_t

peak

`u64 arena_stats_t::peak`

The largest used size since creation.

### reserved

reserved

arena_stats_t

arena_stats_t

reserved

`u64 arena_stats_t::reserved`

The total bytes reserved from the OS.

### used

used

arena_stats_t

arena_stats_t

used

`u64 arena_stats_t::used`

The bytes currently handed out, header excluded.

The documentation for this struct was generated from the following file:

include/htils/arena.h
