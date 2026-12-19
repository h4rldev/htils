# arena Struct Reference

arena

An atomic arena.

`#include <arena.h>`

## Data Fields

- u64 reserved

- u64 committed

- atomic_u64 pos

- u64 commit_pos

- atomic_u64 peak

- htils_mutex_t commit_mtx

## Detailed Description

An atomic arena.

## Field Documentation

### commit_mtx

commit_mtx

arena

arena

commit_mtx

`htils_mutex_t arena::commit_mtx`

The mutex for the committed position.

### commit_pos

commit_pos

arena

arena

commit_pos

`u64 arena::commit_pos`

The current position of the committed heap.

### committed

committed

arena

arena

committed

`u64 arena::committed`

The size of the initially committed region.

### peak

peak

arena

arena

peak

`atomic_u64 arena::peak`

The largest used size since creation.

### pos

pos

arena

arena

pos

`atomic_u64 arena::pos`

The current position of the heap.

### reserved

reserved

arena

arena

reserved

`u64 arena::reserved`

The size of the arena.

The documentation for this struct was generated from the following file:

include/htils/arena.h
