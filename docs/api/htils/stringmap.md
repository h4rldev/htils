# include/htils/stringmap.h File Reference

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

  Expands `val` to its pointer and pointed-to size.

- \#define sm_insert(map, key, value)

  Inserts `value` into the stringmap at `key`.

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

`#define sm_insert( map, key, value)`

**Value:**

    __sm_insert(map, key, SM_VAL(value))

Inserts `value` into the stringmap at `key`.

Expands to `__sm_insert(map, key, SM_VAL(value))`, storing a copy of the object pointed to by `value`. The copy's size is `sizeof(*value)`, so `value` must point to a complete object type. An existing key is updated; a larger value gets a new arena allocation. The stored value is the object itself, and sm_get() / sm_foreach() expose a pointer to that stored copy, not the pointer passed in.

``` c
arena_t *arena = arena_new(MiB(64), KiB(64));
stringmap_t *map = sm_new(arena, 0);

string *key = string_from_cstr(arena, "language");
string *value = string_from_cstr(arena, "C");

sm_insert(map, key, value);
string *got = sm_get(map, key);

printf("%" print_string "\n", print_string_arg(got));
arena_free(arena);
```

**Precondition**

- `map`, `key`, and `value` must be valid and cannot be `null`.

- `key` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| map   | The stringmap to insert into.          |
| key   | The key to insert.                     |
| value | A pointer to the value object to copy. |

**Returns**

CREATED for a new key, or UPDATED for an existing one.

**See also**

sm_get(), sm_foreach(), SM_VAL().

### SM_VAL

`#define SM_VAL( val)`

**Value:**

    (val), sizeof(*val)

Expands `val` to its pointer and pointed-to size.

Expands to `(val), sizeof(*val)`, the final two arguments expected by \_\_sm_insert(). `val` must point to a complete object type; the stored value is a copy of that object, not the pointer itself.

**Precondition**

`val` must be a valid pointer to a complete type and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| val | The pointer whose value is copied. |

**See also**

sm_insert(), \_\_sm_insert().

## Typedef Documentation

### sm_visit_t

`typedef b32(* sm_visit_t) (const stringmap_entry_t *entry, void *userdata)`

The visitor callback for sm_foreach().

Optionally use a nullable type for stringmaps.

Called once per occupied entry. Its `state` is always `OCCUPIED`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| entry    | The entry being visited.                  |
| userdata | The opaque pointer given to sm_foreach(). |

**Returns**

`true` to keep walking, or `false` to stop.

### stringmap_entry_state_t

`typedef enum stringmap_entry_state stringmap_entry_state_t`

The state of a stringmap entry.

### stringmap_entry_t

`typedef struct stringmap_entry stringmap_entry_t`

A stringmap entry.

### stringmap_result_t

`typedef enum stringmap_result stringmap_result_t`

The result of a stringmap operation.

### stringmap_t

`typedef struct stringmap stringmap_t`

A stringmap.

## Enumeration Type Documentation

### stringmap_entry_state

`enum stringmap_entry_state`

The state of a stringmap entry.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| EMPTY    | The entry is empty.    |
| OCCUPIED | The entry is occupied. |
| DEAD     | The entry is dead.     |

### stringmap_result

`enum stringmap_result`

The result of a stringmap operation.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| CREATED   | The entry was created.   |
| UPDATED   | The entry was updated.   |
| NOT_FOUND | The entry was not found. |
| KILLED    | The entry was killed.    |

## Function Documentation

### \_\_sm_insert()

`stringmap_result_t __sm_insert (stringmap_t * map, const string * key, const void * value, u64 vsize)`

Inserts `key` and `value` into the stringmap.

Hashes the key, duplicates it into the map, and copies `vsize` bytes from `value`. An existing key is updated, and the table grows once three quarters of its entries are occupied or dead.

> [!NOTE]
> This function is not meant to be called directly; use the sm_insert() macro.

**Precondition**

- `map` and `key` must be valid and cannot be `null`.

- `key` must not be empty.

- `value` must be a valid pointer to at least `vsize` bytes and cannot be `null`.

- `vsize` must be greater than 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| map   | The stringmap to insert into.         |
| key   | The key to insert.                    |
| value | The value to copy into the stringmap. |
| vsize | The size of `value` in bytes.         |

**Returns**

CREATED for a new key, or UPDATED for an existing one.

### sm_foreach()

`void sm_foreach (stringmap_t * map, sm_visit_t visit, void * userdata)`

Calls `visit` for every occupied entry.

Walks the entry table in slot order, which is hash order, not insertion order. The walk stops as soon as `visit` returns `false`.

> [!NOTE]
> Do not insert into or kill entries of `map` from inside `visit`; a grow reallocates the table and invalidates `entry`.

**Precondition**

`map` and `visit` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| map      | The stringmap to walk.                         |
| visit    | The callback to call once per occupied entry.  |
| userdata | An opaque pointer handed to `visit` unchanged. |

### sm_get()

`void * sm_get (stringmap_t * map, const string * key)`

Gets the value at `key` from the stringmap.

Returns the stored value, or `null` when the key is absent or the entry is dead.

**Precondition**

- `map` and `key` must be valid and cannot be `null`.

- `key` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| map | The stringmap to get from. |
| key | The key to get.            |

**Returns**

The value associated with `key`, or `null` when it is absent.

### sm_kill()

`stringmap_result_t sm_kill (stringmap_t * map, const string * key)`

Removes the entry at `key` from the stringmap.

Marks the entry DEAD so probes continue past it, and frees the slot for reuse.

**Precondition**

- `map` and `key` must be valid and cannot be `null`.

- `key` must not be empty.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| map | The stringmap to remove from. |
| key | The key to remove.            |

**Returns**

KILLED when the key was found, or NOT_FOUND when it was not.

### sm_new()

`stringmap_t * sm_new (arena_t * arena, const u64 capacity)`

Initializes a new stringmap.

Allocates the entry table with `capacity` entries; a `capacity` of 0 uses the default of `16`.

**Precondition**

`arena` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena    | The arena to allocate from.                      |
| capacity | The initial number of entries for the stringmap. |

**Returns**

A pointer to the new stringmap.

