# include/htils/sort.h File Reference

include/htils/sort.h

In-place sorting of contiguous arrays, unstable or stable.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/darray.h>
    #include <htils/string.h>

## Macros

- \#define da_sort(darray, cmp)

  Sorts a dynamic array in place, without preserving equal elements.

- \#define da_sort_stable(arena, darray, cmp)

  Sorts a dynamic array in place, preserving equal elements.

- \#define string_darray_sort(darray)

  Sorts a dynamic array of string pointers by contents.

- \#define string_darray_sort_stable(arena, darray)

  Sorts a dynamic array of string pointers by contents, stably.

## Typedefs

- typedef i32(\* sort_cmp_t) (const void \*a, const void \*b)

  A comparison function for sorting.

## Functions

- void sort_unstable (void \*base, u64 len, u64 elem_size, sort_cmp_t cmp)

  Sorts an array in place, without preserving the order of equal elements.

- void sort_stable (arena_t \*arena, void \*base, u64 len, u64 elem_size, sort_cmp_t cmp)

  Sorts an array in place, preserving the order of equal elements.

- static i32 string\_\_cmp_ptr (const void \*a, const void \*b)

  Compares two elements of a dynamic array of string pointers.

## Detailed Description

In-place sorting of contiguous arrays, unstable or stable.

## Macro Definition Documentation

### da_sort

da_sort

sort.h

sort.h

da_sort

`#define da_sort( darray, cmp)`

<div data-wrapper="1" role="strong">

Value:

</div>

    sort_unstable((darray), da_len(darray), sizeof(*(darray)), (cmp))

Sorts a dynamic array in place, without preserving equal elements.

Expands to sort_unstable() with the length from da_len() and the element size from `sizeof(*(darray))`. Does nothing for a `null` or single-element array.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cmp` must be valid and cannot be `null` when the array holds two or more elements.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                        |
|--------|----------------------------------------|
| darray | The dynamic array to sort.             |
| cmp    | The comparator to order elements with. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sort_unstable(), da_sort_stable()

</div>

### da_sort_stable

da_sort_stable

sort.h

sort.h

da_sort_stable

`#define da_sort_stable( arena, darray, cmp)`

<div data-wrapper="1" role="strong">

Value:

</div>

    sort_stable((arena), (darray), da_len(darray), sizeof(*(darray)), (cmp))

Sorts a dynamic array in place, preserving equal elements.

Expands to sort_stable() with the length from da_len() and the element size from `sizeof(*(darray))`. Does nothing for a `null` or single-element array.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cmp` must be valid and cannot be `null` when the array holds two or more elements.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                                     |
|--------|-----------------------------------------------------|
| arena  | The arena to allocate the sort scratch buffer from. |
| darray | The dynamic array to sort.                          |
| cmp    | The comparator to order elements with.              |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sort_stable(), da_sort()

</div>

### string_darray_sort

string_darray_sort

sort.h

sort.h

string_darray_sort

`#define string_darray_sort( darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    da_sort((darray), string__cmp_ptr)

Sorts a dynamic array of string pointers by contents.

Expands to da_sort() with string\_\_cmp_ptr() as the comparator.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                               |
|--------|-----------------------------------------------|
| darray | The dynamic array of string pointers to sort. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

stringcmpl(), string_darray_sort_stable()

</div>

### string_darray_sort_stable

string_darray_sort_stable

sort.h

sort.h

string_darray_sort_stable

`#define string_darray_sort_stable( arena, darray)`

<div data-wrapper="1" role="strong">

Value:

</div>

    da_sort_stable((arena), (darray), string__cmp_ptr)

Sorts a dynamic array of string pointers by contents, stably.

Expands to da_sort_stable() with string\_\_cmp_ptr() as the comparator.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                                     |
|--------|-----------------------------------------------------|
| arena  | The arena to allocate the sort scratch buffer from. |
| darray | The dynamic array of string pointers to sort.       |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

stringcmpl(), string_darray_sort()

</div>

## Typedef Documentation

### sort_cmp_t

sort_cmp_t

sort.h

sort.h

sort_cmp_t

`typedef i32(* sort_cmp_t) (const void *a, const void *b)`

A comparison function for sorting.

Matches the shape of the comparator that qsort() takes: it receives pointers to two elements and returns a negative value when the first sorts before the second, zero when they compare equal, and a positive value otherwise. To keep a sort stable, the comparator must be a strict weak ordering.

<div class="formalpara">

<div class="title">

See also

</div>

sort_unstable(), sort_stable()

</div>

## Function Documentation

### sort_stable()

sort_stable

sort.h

sort.h

sort_stable

`void sort_stable (arena_t * arena, void * base, u64 len, u64 elem_size, sort_cmp_t cmp)`

Sorts an array in place, preserving the order of equal elements.

Runs a powersort merge: natural ascending and strictly descending runs, short runs extended with binary insertion sort, and a node-power merge policy over a run stack. The merge scratch buffer is one arena allocation of half the array, and merges copy only the smaller of the two runs into it.

> [!NOTE]
> Stable: equal elements keep their relative order.
>
> Allocates from `arena` and never frees; the arena must outlive the call. Use sort_unstable() when the extra memory is not wanted.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `arena` must be valid and cannot be `null`.

- `base` must be valid and cannot be `null` when `len` is greater than 1.

- `elem_size` must be greater than 0.

- `cmp` must be valid and cannot be `null` when `len` is greater than 1.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|           |                                                |
|-----------|------------------------------------------------|
| arena     | The arena to allocate the scratch buffer from. |
| base      | The first element of the array.                |
| len       | The number of elements in the array.           |
| elem_size | The size of one element in bytes.              |
| cmp       | The comparator to order elements with.         |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sort_unstable(), da_sort_stable()

</div>

### sort_unstable()

sort_unstable

sort.h

sort.h

sort_unstable

`void sort_unstable (void * base, u64 len, u64 elem_size, sort_cmp_t cmp)`

Sorts an array in place, without preserving the order of equal elements.

Runs a pdqsort-shaped introsort: insertion sort below 24 elements, a median-of-three or ninther pivot, a three-way partition that skips equal keys in one pass, a bad-partition counter, and a heapsort fallback that bounds the whole sort at O(n log n). Already sorted and reversed input are detected up front and finish in linear time. Does not allocate.

> [!NOTE]
> Not stable: equal elements may change order. Use sort_stable() when that matters.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `base` must be valid and cannot be `null` when `len` is greater than 1.

- `elem_size` must be greater than 0.

- `cmp` must be valid and cannot be `null` when `len` is greater than 1.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|           |                                        |
|-----------|----------------------------------------|
| base      | The first element of the array.        |
| len       | The number of elements in the array.   |
| elem_size | The size of one element in bytes.      |
| cmp       | The comparator to order elements with. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

sort_stable(), da_sort()

</div>

### string\_\_cmp_ptr()

string\_\_cmp_ptr

sort.h

sort.h

string\_\_cmp_ptr

`i32 string__cmp_ptr (const void * a, const void * b)[inline], [static]`

Compares two elements of a dynamic array of string pointers.

Dereferences both elements and hands them to stringcmpl(), so it can be used with da_sort() and da_sort_stable().

<div class="formalpara">

<div class="title">

Precondition

</div>

`a` and `b` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                                |
|-----|--------------------------------|
| a   | A pointer to a string pointer. |
| b   | A pointer to a string pointer. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The result of stringcmpl() on the two pointed-to strings.

</div>
