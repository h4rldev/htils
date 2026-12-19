# include/htils/stringmap.h File Reference

include/htils/stringmap.h

Hash map keyed by strings.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Data Structures

- struct stringmap_entry

  A stringmap entry.

- struct stringmap

  A stringmap.

## Macros

- \#define SM_VAL(val)

- \#define sm_insert(map, key, value)

## Typedefs

- typedef enum stringmap_entry_state stringmap_entry_state_t

  The state of a stringmap entry.

- typedef enum stringmap_result stringmap_result_t

  The result of a stringmap operation.

- typedef struct stringmap_entry stringmap_entry_t

  A stringmap entry.

- typedef struct stringmap stringmap_t

  A stringmap.

- typedef b32(\* sm_visit_t) (const stringmap_entry_t \*entry, void \*userdata)

  The visitor callback for sm_foreach().

## Enumerations

- enum stringmap_entry_state { EMPTY , OCCUPIED , DEAD }

  The state of a stringmap entry.

- enum stringmap_result { CREATED , UPDATED , NOT_FOUND , KILLED }

  The result of a stringmap operation.

## Functions

- stringmap_t \* sm_new (arena_t \*arena, const u64 capacity)

  Initializes a new stringmap.

- stringmap_result_t \_\_sm_insert (stringmap_t \*map, const string \*key, const void \*value, u64 vsize)

  Inserts `key` and `value` into the stringmap.

- stringmap_result_t sm_kill (stringmap_t \*map, const string \*key)

  Removes the entry at `key` from the stringmap.

- void \* sm_get (stringmap_t \*map, const string \*key)

  Gets the value at `key` from the stringmap.

- void sm_foreach (stringmap_t \*map, sm_visit_t visit, void \*userdata)

  Calls `visit` for every occupied entry.

## Detailed Description

Hash map keyed by strings.

## Macro Definition Documentation

### sm_insert

sm_insert

stringmap.h

stringmap.h

sm_insert

`#define sm_insert( map, key, value)`

<div data-wrapper="1" role="strong">

Value:

</div>

    __sm_insert(map, key, SM_VAL(value))

### SM_VAL

SM_VAL

stringmap.h

stringmap.h

SM_VAL

`#define SM_VAL( val)`

<div data-wrapper="1" role="strong">

Value:

</div>

    (val), sizeof(*val)

## Typedef Documentation

### sm_visit_t

sm_visit_t

stringmap.h

stringmap.h

sm_visit_t

`typedef b32(* sm_visit_t) (const stringmap_entry_t *entry, void *userdata)`

The visitor callback for sm_foreach().

Optionally use a nullable type for stringmaps.

Called once per occupied entry. Its `state` is always `OCCUPIED`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                           |
|----------|-------------------------------------------|
| entry    | The entry being visited.                  |
| userdata | The opaque pointer given to sm_foreach(). |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

`true` to keep walking, or `false` to stop.

</div>

### stringmap_entry_state_t

stringmap_entry_state_t

stringmap.h

stringmap.h

stringmap_entry_state_t

`typedef enum stringmap_entry_state stringmap_entry_state_t`

The state of a stringmap entry.

### stringmap_entry_t

stringmap_entry_t

stringmap.h

stringmap.h

stringmap_entry_t

`typedef struct stringmap_entry stringmap_entry_t`

A stringmap entry.

### stringmap_result_t

stringmap_result_t

stringmap.h

stringmap.h

stringmap_result_t

`typedef enum stringmap_result stringmap_result_t`

The result of a stringmap operation.

### stringmap_t

stringmap_t

stringmap.h

stringmap.h

stringmap_t

`typedef struct stringmap stringmap_t`

A stringmap.

## Enumeration Type Documentation

### stringmap_entry_state

stringmap_entry_state

stringmap.h

stringmap.h

stringmap_entry_state

`enum stringmap_entry_state`

The state of a stringmap entry.

|  |  |
|----|----|
| <span class="indexterm" data-primary="EMPTY" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="EMPTY"></span> <span id="_stringmap_8h_1aedf38723f4f233a6949a02648cfbe750a2f0d18fc0d0fa4a6cd92dc328501874d"></span>EMPTY | The entry is empty. |
| <span class="indexterm" data-primary="OCCUPIED" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="OCCUPIED"></span> <span id="_stringmap_8h_1aedf38723f4f233a6949a02648cfbe750aee22b30981d95b98502855b168330dc3"></span>OCCUPIED | The entry is occupied. |
| <span class="indexterm" data-primary="DEAD" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="DEAD"></span> <span id="_stringmap_8h_1aedf38723f4f233a6949a02648cfbe750a11fd9ca455f92c69c084484d5cd803c2"></span>DEAD | The entry is dead. |

Enumerator

### stringmap_result

stringmap_result

stringmap.h

stringmap.h

stringmap_result

`enum stringmap_result`

The result of a stringmap operation.

|  |  |
|----|----|
| <span class="indexterm" data-primary="CREATED" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="CREATED"></span> <span id="_stringmap_8h_1a29275f6f8504665930b554b635f47278aa387e4668dfb404ce73595c772d57144"></span>CREATED | The entry was created. |
| <span class="indexterm" data-primary="UPDATED" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="UPDATED"></span> <span id="_stringmap_8h_1a29275f6f8504665930b554b635f47278a3cc4da6a2c01687a5be183760c9890d8"></span>UPDATED | The entry was updated. |
| <span class="indexterm" data-primary="NOT_FOUND" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="NOT_FOUND"></span> <span id="_stringmap_8h_1a29275f6f8504665930b554b635f47278acdaa2919bac56fe1090eb3dbb9526472"></span>NOT_FOUND | The entry was not found. |
| <span class="indexterm" data-primary="KILLED" data-secondary="stringmap.h"></span> <span class="indexterm" data-primary="stringmap.h" data-secondary="KILLED"></span> <span id="_stringmap_8h_1a29275f6f8504665930b554b635f47278a8978b95bf0b248326d2cd1ce42a5760b"></span>KILLED | The entry was killed. |

Enumerator

## Function Documentation

### \_\_sm_insert()

\_\_sm_insert

stringmap.h

stringmap.h

\_\_sm_insert

`stringmap_result_t __sm_insert (stringmap_t * map, const string * key, const void * value, u64 vsize)`

Inserts `key` and `value` into the stringmap.

Hashes the key, duplicates it into the map, and copies `vsize` bytes from `value`. An existing key is updated, and the table grows once three quarters of its entries are occupied or dead.

> [!NOTE]
> This function is not meant to be called directly; use the sm_insert() macro.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `map`, `key`, and `value` must be valid and cannot be `null`.

- `key` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                       |
|-------|---------------------------------------|
| map   | The stringmap to insert into.         |
| key   | The key to insert.                    |
| value | The value to copy into the stringmap. |
| vsize | The size of `value` in bytes.         |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

CREATED for a new key, or UPDATED for an existing one.

</div>

### sm_foreach()

sm_foreach

stringmap.h

stringmap.h

sm_foreach

`void sm_foreach (stringmap_t * map, sm_visit_t visit, void * userdata)`

Calls `visit` for every occupied entry.

Walks the entry table in slot order, which is hash order, not insertion order. The walk stops as soon as `visit` returns `false`.

> [!NOTE]
> Do not insert into or kill entries of `map` from inside `visit`; a grow reallocates the table and invalidates `entry`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`map` and `visit` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                                |
|----------|------------------------------------------------|
| map      | The stringmap to walk.                         |
| visit    | The callback to call once per occupied entry.  |
| userdata | An opaque pointer handed to `visit` unchanged. |

</div>

### sm_get()

sm_get

stringmap.h

stringmap.h

sm_get

`void * sm_get (stringmap_t * map, const string * key)`

Gets the value at `key` from the stringmap.

Returns the stored value, or `null` when the key is absent or the entry is dead.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `map` and `key` must be valid and cannot be `null`.

- `key` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                            |
|-----|----------------------------|
| map | The stringmap to get from. |
| key | The key to get.            |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The value associated with `key`, or `null` when it is absent.

</div>

### sm_kill()

sm_kill

stringmap.h

stringmap.h

sm_kill

`stringmap_result_t sm_kill (stringmap_t * map, const string * key)`

Removes the entry at `key` from the stringmap.

Marks the entry DEAD so probes continue past it, and frees the slot for reuse.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `map` and `key` must be valid and cannot be `null`.

- `key` must not be empty.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                               |
|-----|-------------------------------|
| map | The stringmap to remove from. |
| key | The key to remove.            |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

KILLED when the key was found, or NOT_FOUND when it was not.

</div>

### sm_new()

sm_new

stringmap.h

stringmap.h

sm_new

`stringmap_t * sm_new (arena_t * arena, const u64 capacity)`

Initializes a new stringmap.

Allocates the entry table with `capacity` entries; a `capacity` of 0 uses the default of `16`.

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

|          |                                                  |
|----------|--------------------------------------------------|
| arena    | The arena to allocate from.                      |
| capacity | The initial number of entries for the stringmap. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

A pointer to the new stringmap.

</div>
