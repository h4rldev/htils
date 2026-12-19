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

- \#define MiB(bytes)

- \#define GiB(bytes)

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

<div data-wrapper="1" role="strong">

Value:

</div>

    __arena_alloc(arena, sizeof(type) * size);

Allocates a chunk of memory from the arena.

Advances the arena position and returns the allocated chunk. It is a macro so the caller can name the element type; committing more memory when needed is handled by \_\_arena_alloc(). The total allocation is `sizeof(type) * size` bytes, and `size` is an element count rather than a byte count.

``` c
arena_t *arena = arena_new(MiB(64), MiB(1));
float *positions = arena_alloc(arena, float, 1024);
// 1024 floats, owned by the arena until arena_free()
```

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                               |
|-------|-----------------------------------------------|
| arena | The arena to allocate from.                   |
| type  | The type of the chunk to allocate.            |
| size  | The number of elements of `type` to allocate. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the allocated chunk.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

\_\_arena_alloc()

</div>

### arena_alloc_zeroed

`#define arena_alloc_zeroed( arena, type, size)`

<div data-wrapper="1" role="strong">

Value:

</div>

    __arena_alloc_zeroed(arena, sizeof(type) * size);

Allocates a chunk of zeroed memory from the arena.

Advances the arena position and returns the allocated chunk. It is a macro so the caller can name the element type; committing more memory when needed is handled by \_\_arena_alloc_zeroed(). Like arena_alloc(), the allocation is `sizeof(type) * size` bytes, and every byte is set to zero before returning.

``` c
arena_t *arena = arena_new(MiB(64), KiB(64));

i32 *zeros = arena_alloc_zeroed(arena, i32, 16);
// 16 i32s, all zero
```

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                            |
|-------|--------------------------------------------|
| arena | The arena to allocate from.                |
| type  | The type of the chunk to allocate.         |
| size  | The number of `type` elements to allocate. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the allocated chunk.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

\_\_arena_alloc_zeroed()

</div>

### arena_dealloc

`#define arena_dealloc( arena, type, size)`

<div data-wrapper="1" role="strong">

Value:

</div>

    __arena_dealloc(arena, sizeof(type) * size);

Deallocates a chunk of memory from the arena.

Moves the arena position back by `sizeof(type) * size` bytes. It is a macro so the caller can name the element type; the work is done in \_\_arena_dealloc(). The arena does not track individual allocations, so the call must match the most recent allocation; a later allocation then reuses the same bytes.

``` c
i32 *values = arena_alloc(arena, i32, 16);
// Use values here.

arena_dealloc(arena, i32, 16);
// The next allocation reuses the same bytes.
```

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `type` must be a valid type and `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                              |
|-------|----------------------------------------------|
| arena | The arena to deallocate from.                |
| type  | The type of the chunk to deallocate.         |
| size  | The number of `type` elements to deallocate. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

\_\_arena_dealloc()

</div>

### GiB

`#define GiB( bytes)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((u64)bytes << 30)

### KiB

`#define KiB( bytes)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((u64)bytes << 10)

### MiB

`#define MiB( bytes)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((u64)bytes << 20)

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

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                    |
|-------|------------------------------------|
| arena | The arena to allocate from.        |
| size  | The size of the chunk to allocate. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the allocated chunk.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc()

</div>

### \_\_arena_alloc_zeroed()

`void * __arena_alloc_zeroed (struct arena * arena, u64 size)`

Allocates a chunk of zeroed memory from the arena.

Like \_\_arena_alloc(), with the returned chunk zeroed.

> [!NOTE]
> This function is not meant to be run directly, and is called by the arena_alloc_zeroed() macro.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                    |
|-------|------------------------------------|
| arena | The arena to allocate from.        |
| size  | The size of the chunk to allocate. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the allocated chunk.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc_zeroed()

</div>

### \_\_arena_dealloc()

`void __arena_dealloc (struct arena * arena, u64 size)`

Deallocates a chunk of memory from the arena.

Moves the position back by `size`, so the freed tail can be reused by later allocations.

> [!NOTE]
> This function is not meant to be run directly, and is called by the arena_dealloc() macro.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `size` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                      |
|-------|--------------------------------------|
| arena | The arena to deallocate from.        |
| size  | The size of the chunk to deallocate. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_dealloc()

</div>

### arena_clear()

`void arena_clear (arena_t * arena)`

Clears the arena.

Resets the position to the base with arena_dealloc_to(), then decommits everything past the initial commit, returning it to the OS. The initial `commit_size` region stays committed.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                     |
|-------|---------------------|
| arena | The arena to clear. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_dealloc_to()

</div>

### arena_dealloc_to()

`void arena_dealloc_to (arena_t * arena, u64 pos)`

### arena_free()

`void arena_free (arena_t * arena)`

Frees an arena.

Frees an arena using munmap() or VirtualFree(), depending on the system. This is rarely needed because the kernel usually frees these pages for you, but it is useful if you use multiple arenas.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                    |
|-------|--------------------|
| arena | The arena to free. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

munmap(), VirtualFree()

</div>

### arena_get_stats()

`arena_stats_t arena_get_stats (arena_t * arena)`

Reads an arena's memory usage.

`peak` is monotonic: it is not lowered by \_\_arena_dealloc() or arena_clear(), and it is not reset by anything.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                    |
|-------|--------------------|
| arena | The arena to read. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The usage snapshot.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_print_stats()

</div>

### arena_new()

`arena_t * arena_new (u64 reserve_size, u64 commit_size)`

Creates a new arena.

Reserves `reserve_size` bytes of virtual address space (plus the arena header) and commits the first `commit_size` bytes. Later allocations commit further `commit_size` chunks as needed, up to the reserve. Backed by mmap() or VirtualAlloc(), depending on the system.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `reserve_size` must be greater than 0.

- `commit_size` must be greater than 0 and less than `reserve_size`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|              |                                   |
|--------------|-----------------------------------|
| reserve_size | The size of the arena to reserve. |
| commit_size  | The size of the arena to commit.  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the new arena.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

mmap(), VirtualAlloc(), arena_free()

</div>

### arena_print_stats()

`void arena_print_stats (arena_t * arena)`

Prints an arena's memory usage to `stderr`.

Writes one line naming the reserved, committed, used, and peak sizes in bytes.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                     |
|-------|---------------------|
| arena | The arena to print. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_get_stats()

</div>

### temp_arena_free()

`void temp_arena_free (temp_arena_t temp)`

Frees a temp_arena.

Moves the arena back to the position captured by temp_arena_new().

<div class="formalpara">

<div class="title">

Precondition

</div>

`temp` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                         |
|------|-------------------------|
| temp | The temp_arena to free. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

temp_arena_new()

</div>

### temp_arena_new()

`temp_arena_t temp_arena_new (arena_t * arena)`

Creates a new temp_arena.

Snapshots the arena's current position, to be restored by temp_arena_free().

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                               |
|-------|-----------------------------------------------|
| arena | The arena to create the temporary arena from. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The new temp_arena.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

temp_arena_free()

</div>
