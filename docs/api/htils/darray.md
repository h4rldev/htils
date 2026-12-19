# include/htils/darray.h File Reference

include/htils/darray.h

Type-agnostic dynamic arrays backed by the arena.

    #include <htils/arena.h>
    #include <htils/assert.h>
    #include <htils/basictypes.h>

## Data Structures

- struct da_header

  The header of a dynamic array.

## Macros

- \#define DA_HEADER_SIZE   ((sizeof(da_header_t) + HTILS_ALIGNMENT - 1) & (~(HTILS_ALIGNMENT - 1)))

- \#define da_len(darray)

- \#define da_cap(darray)

- \#define da_new(arena, darray, initial_capacity)

  Initializes a dynamic array.

- \#define da\_\_grow(arena, darray)

  Grows a dynamic array when it is full.

- \#define da_append(arena, darray, item)

  Appends an item to a dynamic array.

- \#define da_insert(arena, darray, idx, item)

  Inserts an item into a dynamic array at an index.

- \#define da_remove_at(darray, idx)

  Removes the item at an index from a dynamic array.

- \#define da_pop(darray)

  Pops the last item from a dynamic array.

- \#define da_last(darray)

  Gets the last item of a dynamic array.

- \#define da_find(darray, key, eq)

  Finds the first element that matches a key.

- \#define da_clear(darray)

  Clears a dynamic array.

## Typedefs

- typedef struct da_header da_header_t

  The header of a dynamic array.

- typedef b32(\* da_eq_t) (const void \*element, const void \*key)

  Compares a dynamic array element with a search key.

## Functions

- static da_header_t \* da\_\_hdr (void \*da)

  Gets a dynamic array's header.

- static i64 da\_\_find (const void \*darray, u64 len, u64 elem_size, const void \*key, da_eq_t eq)

  Finds the first matching element in a raw array.

## Detailed Description

Type-agnostic dynamic arrays backed by the arena.

## Macro Definition Documentation

### da\_\_grow

da\_\_grow

darray.h

darray.h

da\_\_grow

`#define da__grow( arena, darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      if (!(darray) || da_len(darray) >= da_cap(darray)) {                       \
        u64 old_capacity = da_cap(darray);                                       \
        u64 new_capacity =                                                       \
            old_capacity ? old_capacity + old_capacity / 2 + (old_capacity % 2)  \
                         : 8;                                                    \
        u64 old_len = da_len(darray);                                            \
        u64 alloc_size = DA_HEADER_SIZE + new_capacity * sizeof(*(darray));      \
                                                                                 \
        da_header_t *header = __arena_alloc((arena), alloc_size);                \
                                                                                 \
        header->cap = new_capacity;                                              \
        header->len = old_len;                                                   \
                                                                                 \
        if (darray)                                                              \
          memcpy(header + 1, (darray), old_len * sizeof(*(darray)));             \
                                                                                 \
        (darray) = (void *)(header + 1);                                         \
      }                                                                          \
    } while (0)

Grows a dynamic array when it is full.

Reallocates with one and a half times the capacity and copies the existing elements; does nothing while capacity remains. The arena keeps the old block, so a pointer into it stays readable but no longer aliases the array.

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

|        |                                               |
|--------|-----------------------------------------------|
| arena  | The arena to allocate the dynamic array from. |
| darray | The dynamic array to grow.                    |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc().

</div>

### da_append

da_append

darray.h

darray.h

da_append

`#define da_append( arena, darray, item)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      htils_assert(arena != null && "Arena cannot be null.");                    \
      htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                                 \
      da__grow(arena, darray);                                                   \
      (darray)[da__hdr(darray)->len++] = (item);                                 \
    } while (0)

Appends an item to a dynamic array.

Appends `item`, reallocating with one and a half times the capacity and copying the existing elements when the array is full.

<div class="formalpara">

<div class="title">

Precondition

</div>

`arena`, `darray`, and `item` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                               |
|--------|-----------------------------------------------|
| arena  | The arena to allocate the dynamic array from. |
| darray | The dynamic array to append to.               |
| item   | The item to append to the dynamic array.      |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

da\_\_grow(), arena_alloc().

</div>

### da_cap

da_cap

darray.h

darray.h

da_cap

`#define da_cap( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((darray) ? da__hdr(darray)->cap : 0)

Gets the capacity of a dynamic array.

### da_clear

da_clear

darray.h

darray.h

da_clear

`#define da_clear( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      if (darray)                                                                \
        da__hdr(darray)->len = 0;                                                \
    } while (0)

Clears a dynamic array.

Sets its length to 0; does nothing when the dynamic array is `null`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                             |
|--------|-----------------------------|
| darray | The dynamic array to clear. |

</div>

### da_find

da_find

darray.h

darray.h

da_find

`#define da_find( darray, key, eq)`

<div data-wrapper="1" role="strong">

Value:

</div>

    da__find((darray), da_len(darray), sizeof(*(darray)), (key), (eq))

Finds the first element that matches a key.

Walks the array from index 0 and returns the first index whose element makes `eq` return `true`. A `null` array has no elements.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                              |
|--------|------------------------------|
| darray | The dynamic array to search. |
| key    | The key to pass to `eq`.     |
| eq     | The equality predicate.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The zero-based index of the first match, or `-1` when nothing matches or the array is `null`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

da_len(), da_eq_t.

</div>

### DA_HEADER_SIZE

DA_HEADER_SIZE

darray.h

darray.h

DA_HEADER_SIZE

`#define DA_HEADER_SIZE ((sizeof(da_header_t) + HTILS_ALIGNMENT - 1) & (~(HTILS_ALIGNMENT - 1)))`

The size of the header of a dynamic array.

### da_insert

da_insert

darray.h

darray.h

da_insert

`#define da_insert( arena, darray, idx, item)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      htils_assert(arena != null && "Arena cannot be null.");                    \
      htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                                 \
      u64 _index = (u64)(idx);                                                   \
      u64 _len = da_len(darray);                                                 \
      htils_assert(_index <= _len && "Index out of bounds.");                    \
                                                                                 \
      __typeof__((item)) _item = (item);                                         \
                                                                                 \
      da__grow(arena, darray);                                                   \
                                                                                 \
      if (_len > _index)                                                         \
        memmove(&(darray)[_index + 1], &(darray)[_index],                        \
                (_len - _index) * sizeof(*(darray)));                            \
                                                                                 \
      (darray)[_index] = _item;                                                  \
      da__hdr(darray)->len = _len + 1;                                           \
    } while (0)

Inserts an item into a dynamic array at an index.

Captures `item` before the array is touched, so it may read any element of the same array. Grows the array when it is full, shifts the elements from `idx` onward one place right, then writes the captured item at `idx`. Passing da_len() as `idx` appends.

> [!NOTE]
> `__auto_type` needs GCC or Clang; the tree is built as `gnu11` anyway.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `darray` must be valid and cannot be `null`.

- `idx` must be less than or equal to the array's length.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                               |
|--------|-----------------------------------------------|
| arena  | The arena to allocate the dynamic array from. |
| darray | The dynamic array to insert into.             |
| idx    | The index to insert at, counted from 0.       |
| item   | The item to insert, evaluated once.           |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

da_append(), da_remove_at().

</div>

### da_last

da_last

darray.h

darray.h

da_last

`#define da_last( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    (htils_assert(da__hdr(darray)->len > 0), (darray)[da__hdr(darray)->len - 1])

Gets the last item of a dynamic array.

Asserts that the dynamic array is not empty and returns its last element.

<div class="formalpara">

<div class="title">

Precondition

</div>

`darray` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                              |
|--------|----------------------------------------------|
| darray | The dynamic array to get the last item from. |

</div>

### da_len

da_len

darray.h

darray.h

da_len

`#define da_len( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((darray) ? da__hdr(darray)->len : 0)

Gets the length of a dynamic array.

### da_new

da_new

darray.h

darray.h

da_new

`#define da_new( arena, darray, initial_capacity)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      htils_assert(arena != null && "Arena cannot be null.");                    \
      htils_assert(initial_capacity > 0 &&                                       \
                   "Initial capacity must be greater than 0");                   \
                                                                                 \
      u64 capacity = (initial_capacity);                                         \
      u64 alloc_size = DA_HEADER_SIZE + capacity * sizeof(*(darray));            \
                                                                                 \
      da_header_t *header = __arena_alloc_zeroed((arena), alloc_size);           \
      header->cap = capacity;                                                    \
      header->len = 0;                                                           \
      (darray) = (void *)(header + 1);                                           \
    } while (0)

Initializes a dynamic array.

Allocates one zeroed block for the da_header_t and `initial_capacity` elements, then points `darray` just past the header.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` and `darray` must be valid and cannot be `null`.

- `initial_capacity` must be greater than 0.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|                  |                                               |
|------------------|-----------------------------------------------|
| arena            | The arena to allocate the dynamic array from. |
| darray           | The dynamic array to initialize.              |
| initial_capacity | The initial capacity of the dynamic array.    |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

arena_alloc().

</div>

### da_pop

da_pop

darray.h

darray.h

da_pop

`#define da_pop( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      if (darray && da__hdr(darray)->len > 0)                                    \
        da__hdr(darray)->len--;                                                  \
    } while (0)

Pops the last item from a dynamic array.

Decrements its length; does nothing when the dynamic array is empty or `null`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                |
|--------|--------------------------------|
| darray | The dynamic array to pop from. |

</div>

### da_remove_at

da_remove_at

darray.h

darray.h

da_remove_at

`#define da_remove_at( darray, idx)`

<div data-wrapper="1" role="strong">

Value:

</div>

    do {                                                                         \
      htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                                 \
      u64 _index = (u64)(idx);                                                   \
      u64 _len = da__hdr(darray)->len;                                           \
      htils_assert(_index < _len && "Index out of bounds.");                     \
                                                                                 \
      memmove(&(darray)[_index], &(darray)[_index + 1],                          \
              (_len - _index - 1) * sizeof(*(darray)));                          \
      da__hdr(darray)->len = _len - 1;                                           \
    } while (0)

Removes the item at an index from a dynamic array.

Shifts the elements after `idx` one place left and decrements the length. The vacated last slot keeps its old bytes.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `darray` must be valid and cannot be `null`.

- `idx` must be less than the array's length.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                      |
|--------|--------------------------------------|
| darray | The dynamic array to remove from.    |
| idx    | The index to remove, counted from 0. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

da_insert(), da_pop().

</div>

## Typedef Documentation

### da_eq_t

da_eq_t

darray.h

darray.h

da_eq_t

`typedef b32(* da_eq_t) (const void *element, const void *key)`

Compares a dynamic array element with a search key.

<div class="formalpara">

<div class="title">

Precondition

</div>

`element` and `key` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                              |
|---------|------------------------------|
| element | The element to compare.      |
| key     | The key passed to da_find(). |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

`true` when the element matches the key, `false` otherwise.

</div>

### da_header_t

da_header_t

darray.h

darray.h

da_header_t

`typedef struct da_header da_header_t`

The header of a dynamic array.

## Function Documentation

### da\_\_find()

da\_\_find

darray.h

darray.h

da\_\_find

`i64 da__find (const void * darray, u64 len, u64 elem_size, const void * key, da_eq_t eq)[inline], [static]`

Finds the first matching element in a raw array.

Backs da_find(); it exists so the macro can stay an expression.

<div class="formalpara">

<div class="title">

Precondition

</div>

`eq` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|           |                                                   |
|-----------|---------------------------------------------------|
| darray    | The first element; may be `null` when `len` is 0. |
| len       | The number of elements to search.                 |
| elem_size | The size of one element in bytes.                 |
| key       | The key to pass to `eq`.                          |
| eq        | The equality predicate.                           |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The zero-based index of the first match, or `-1` when there is none.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

da_find().

</div>

### da\_\_hdr()

da\_\_hdr

darray.h

darray.h

da\_\_hdr

`da_header_t * da__hdr (void * da)[inline], [static]`

Gets a dynamic array's header.

The header sits immediately before the array's first element; this offsets back to it.

<div class="formalpara">

<div class="title">

Precondition

</div>

`da` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                                           |
|-----|-------------------------------------------|
| da  | The dynamic array to get the header from. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The da_header_t of the dynamic array.

</div>
