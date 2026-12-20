# include/htils/arena.h File Reference

Reserve-and-commit arena allocator that frees in bulk.

    #include <stdatomic.h>
    #include <htils/atomic_types.h>
    #include <htils/thread.h>
    #include <htils/basictypes.h>

## Data Structures

- struct arena

  An atomic arena.

- struct arena_stats_t

  A snapshot of an arena's memory usage.

- struct temp_arena

  A temporary arena.

## Macros

- \#define KiB(bytes)

  Converts kibibytes to bytes.

- \#define MiB(bytes)

  Converts mebibytes to bytes.

- \#define GiB(bytes)

  Converts gibibytes to bytes.

- \#define arena_alloc(arena, type, size)

  Allocates a chunk of memory from the arena.

- \#define arena_alloc_zeroed(arena, type, size)

  Allocates a chunk of zeroed memory from the arena.

- \#define arena_dealloc(arena, type, size)

  Deallocates a chunk of memory from the arena.

## Typedefs

- typedef struct arena arena_t

  An atomic arena.

- typedef struct temp_arena temp_arena_t

  A temporary arena.

## Functions

- arena_t \* arena_new (u64 reserve_size, u64 commit_size)

  Creates a new arena.

- void arena_free (arena_t \*arena)

  Frees an arena.

- void \* \_\_arena_alloc (struct arena \*arena, u64 size)

  Allocates a chunk of memory from the arena.

- void \* \_\_arena_alloc_zeroed (struct arena \*arena, u64 size)

  Allocates a chunk of zeroed memory from the arena.

- void \_\_arena_dealloc (struct arena \*arena, u64 size)

  Deallocates a chunk of memory from the arena.

- void arena_dealloc_to (arena_t \*arena, u64 pos)

  Sets the arena position to `pos`.

- void arena_clear (arena_t \*arena)

  Clears the arena.

- arena_stats_t arena_get_stats (arena_t \*arena)

  Reads an arena's memory usage.

- void arena_print_stats (arena_t \*arena)

  Prints an arena's memory usage to `stderr`.

- temp_arena_t temp_arena_new (arena_t \*arena)

  Creates a new temp_arena.

- void temp_arena_free (temp_arena_t temp)

  Frees a temp_arena.

## Detailed Description

Reserve-and-commit arena allocator that frees in bulk.

## Macro Definition Documentation

### arena_alloc

`#define arena_alloc( arena, type, size)`

**Value:**

    __arena_alloc(arena, sizeof(type) * size);

Allocates a chunk of memory from the arena.

Advances the arena position and returns the allocated chunk. It is a macro so the caller can name the element type; committing more memory when needed is handled by \_\_arena_alloc(). The total allocation is `sizeof(type) * size` bytes, and `size` is an element count rather than a byte count.

``` c
arena_t *arena = arena_new(MiB(64), MiB(1));
float *positions = arena_alloc(arena, float, 1024);
// 1024 floats, owned by the arena until arena_free()
```

**Precondition**

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.                   |
| type  | The type of the chunk to allocate.            |
| size  | The number of elements of `type` to allocate. |

**Returns**

A pointer to the allocated chunk.

**See also**

\_\_arena_alloc()

### arena_alloc_zeroed

`#define arena_alloc_zeroed( arena, type, size)`

**Value:**

    __arena_alloc_zeroed(arena, sizeof(type) * size);

Allocates a chunk of zeroed memory from the arena.

Advances the arena position and returns the allocated chunk. It is a macro so the caller can name the element type; committing more memory when needed is handled by \_\_arena_alloc_zeroed(). Like arena_alloc(), the allocation is `sizeof(type) * size` bytes, and every byte is set to zero before returning.

``` c
arena_t *arena = arena_new(MiB(64), KiB(64));

i32 *zeros = arena_alloc_zeroed(arena, i32, 16);
// 16 i32s, all zero
```

**Precondition**

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.                |
| type  | The type of the chunk to allocate.         |
| size  | The number of `type` elements to allocate. |

**Returns**

A pointer to the allocated chunk.

**See also**

\_\_arena_alloc_zeroed()

### arena_dealloc

`#define arena_dealloc( arena, type, size)`

**Value:**

    __arena_dealloc(arena, sizeof(type) * size);

Deallocates a chunk of memory from the arena.

Moves the arena position back by `sizeof(type) * size` bytes. It is a macro so the caller can name the element type; the work is done in \_\_arena_dealloc(). The arena does not track individual allocations, so the call must match the most recent allocation; a later allocation then reuses the same bytes.

``` c
i32 *values = arena_alloc(arena, i32, 16);
// Use values here.

arena_dealloc(arena, i32, 16);
// The next allocation reuses the same bytes.
```

**Precondition**

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to deallocate from.                |
| type  | The type of the chunk to deallocate.         |
| size  | The number of `type` elements to deallocate. |

**See also**

\_\_arena_dealloc()

### GiB

`#define GiB( bytes)`

**Value:**

    ((u64)bytes << 30)

Converts gibibytes to bytes.

Expands to `((u64)bytes << 30)`, so the result is a u64.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The number of gibibytes. |

**Returns**

The size in bytes as a u64.

### KiB

`#define KiB( bytes)`

**Value:**

    ((u64)bytes << 10)

Converts kibibytes to bytes.

Expands to `((u64)bytes << 10)`, so the result is a u64.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The number of kibibytes. |

**Returns**

The size in bytes as a u64.

### MiB

`#define MiB( bytes)`

**Value:**

    ((u64)bytes << 20)

Converts mebibytes to bytes.

Expands to `((u64)bytes << 20)`, so the result is a u64.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The number of mebibytes. |

**Returns**

The size in bytes as a u64.

## Typedef Documentation

### arena_t

`typedef struct arena arena_t`

An atomic arena.

### temp_arena_t

`typedef struct temp_arena temp_arena_t`

A temporary arena.

## Function Documentation

### \_\_arena_alloc()

`void * __arena_alloc (struct arena * arena, u64 size)`

Allocates a chunk of memory from the arena.

Advances the position and returns a `size-byte` chunk from the committed region, committing another chunk first if the request would cross it.

> [!NOTE]
> This function is not meant to be run directly, and is called by the arena_alloc() macro.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.        |
| size  | The size of the chunk to allocate. |

**Returns**

A pointer to the allocated chunk.

**See also**

arena_alloc()

### \_\_arena_alloc_zeroed()

`void * __arena_alloc_zeroed (struct arena * arena, u64 size)`

Allocates a chunk of zeroed memory from the arena.

Like \_\_arena_alloc(), with the returned chunk zeroed.

> [!NOTE]
> This function is not meant to be run directly, and is called by the arena_alloc_zeroed() macro.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate from.        |
| size  | The size of the chunk to allocate. |

**Returns**

A pointer to the allocated chunk.

**See also**

arena_alloc_zeroed()

### \_\_arena_dealloc()

`void __arena_dealloc (struct arena * arena, u64 size)`

Deallocates a chunk of memory from the arena.

Moves the position back by `size`, so the freed tail can be reused by later allocations.

> [!NOTE]
> This function is not meant to be run directly, and is called by the arena_dealloc() macro.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to deallocate from.        |
| size  | The size of the chunk to deallocate. |

**See also**

arena_dealloc()

### arena_clear()

`void arena_clear (arena_t * arena)`

Clears the arena.

Resets the position to the base with arena_dealloc_to(), then decommits everything past the initial commit. On Linux this returns the pages to the OS immediately with `MADV_DONTNEED`; on macOS it uses `MADV_FREE`, so the kernel may reclaim them lazily.

> [!NOTE]
> On macOS the decommitted region is not guaranteed to be zeroed when later reallocated, because `MADV_FREE` only hints that the pages may be reclaimed.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to clear. |

**See also**

arena_dealloc_to()

### arena_dealloc_to()

`void arena_dealloc_to (arena_t * arena, u64 pos)`

Sets the arena position to `pos`.

Moves the position back to `pos`, freeing everything allocated after it. Pass a position previously observed in `arena->pos`, or 0 to rewind to the arena's base. A `pos` at or above the current position leaves the arena unchanged. This is what temp_arena_free() and arena_clear() are built on.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to deallocate from.  |
| pos   | The position to deallocate to. |

**See also**

\_\_arena_dealloc()

### arena_free()

`void arena_free (arena_t * arena)`

Frees an arena.

Frees an arena using munmap() or VirtualFree(), depending on the system. This is rarely needed because the kernel usually frees these pages for you, but it is useful if you use multiple arenas.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to free. |

**See also**

munmap(), VirtualFree()

### arena_get_stats()

`arena_stats_t arena_get_stats (arena_t * arena)`

Reads an arena's memory usage.

`peak` is monotonic: it is not lowered by \_\_arena_dealloc() or arena_clear(), and it is not reset by anything.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to read. |

**Returns**

The usage snapshot.

**See also**

arena_print_stats()

### arena_new()

`arena_t * arena_new (u64 reserve_size, u64 commit_size)`

Creates a new arena.

Reserves `reserve_size` bytes of virtual address space (plus the arena header) and commits the first `commit_size` bytes; both sizes are rounded up to the system page size. Later allocations commit further `commit_size` chunks as needed, up to the reserve. Invalid sizes, a failed reserve, or a failed commit terminate the process through htils_assert().

Backed by mmap() or VirtualAlloc(), depending on the system.

**Precondition**

- `reserve_size` must be greater than 0.

- `commit_size` must be greater than 0 and less than `reserve_size`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| reserve_size | The size of the arena to reserve. |
| commit_size  | The size of the arena to commit.  |

**Returns**

A pointer to the new arena.

**See also**

mmap(), VirtualAlloc(), arena_free()

### arena_print_stats()

`void arena_print_stats (arena_t * arena)`

Prints an arena's memory usage to `stderr`.

Writes one line naming the reserved, committed, used, and peak sizes in bytes.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to print. |

**See also**

arena_get_stats()

### temp_arena_free()

`void temp_arena_free (temp_arena_t temp)`

Frees a temp_arena.

Moves the arena back to the position captured by temp_arena_new().

**Precondition**

`temp` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| temp | The temp_arena to free. |

**See also**

temp_arena_new()

### temp_arena_new()

`temp_arena_t temp_arena_new (arena_t * arena)`

Creates a new temp_arena.

Snapshots the arena's current position, to be restored by temp_arena_free().

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to create the temporary arena from. |

**Returns**

The new temp_arena.

**See also**

temp_arena_free()

