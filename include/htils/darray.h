#ifndef HTILS_DARRAY
#define HTILS_DARRAY

/**
 * @file darray.h
 * @brief Type-agnostic dynamic arrays backed by the arena.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>

/***********************************/

/**
 * @brief The header of a dynamic array.
 */
typedef struct da_header {
  u64 cap; /**< The capacity of the dynamic array. */
  u64 len; /**< The length of the dynamic array. */
} da_header_t;

//
//
//

/** The size of the header of a dynamic array. */
#define DA_HEADER_SIZE                                                         \
  ((sizeof(da_header_t) + _Alignof(max_align_t) - 1) &                         \
   ~(_Alignof(max_align_t) - 1))

//
//
//

/**
 * @brief Gets a dynamic array's header.
 *
 * @details The header sits immediately before the array's first element;
 * this offsets back to it.
 *
 * @pre @c da must be valid and cannot be `null`.
 *
 * @param da The dynamic array to get the header from.
 *
 * @return The \ref da_header_t of the dynamic array.
 */
static inline da_header_t *da__hdr(void *da) {
  return (da_header_t *)((cstr *)da - DA_HEADER_SIZE);
}

//
//
//

/** Gets the length of a dynamic array. */
#define da_len(darray) ((darray) ? da__hdr(darray)->len : 0)

//
//
//

/** Gets the capacity of a dynamic array. */
#define da_cap(darray) ((darray) ? da__hdr(darray)->cap : 0)

//
//
//

/**
 * @brief Initializes a dynamic array.
 *
 * @details Allocates one zeroed block for the \ref da_header_t and @c
 * initial_capacity elements, then points @c darray just past the header.
 *
 * @pre
 * - @c arena and @c darray must be valid and cannot be `null`.
 * - @c initial_capacity must be greater than 0.
 *
 * @param arena The arena to allocate the dynamic array from.
 * @param darray The dynamic array to initialize.
 * @param initial_capacity The initial capacity of the dynamic array.
 *
 * @see \ref arena_alloc().
 */
#define da_new(arena, darray, initial_capacity)                                \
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

//
//
//

/**
 * @brief Grows a dynamic array when it is full.
 *
 * @details Reallocates with one and a half times the capacity and copies the
 * existing elements; does nothing while capacity remains. The arena keeps the
 * old block, so a pointer into it stays readable but no longer aliases the
 * array.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The arena to allocate the dynamic array from.
 * @param darray The dynamic array to grow.
 *
 * @see \ref arena_alloc().
 */
#define da__grow(arena, darray)                                                \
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

/**
 * @brief Appends an item to a dynamic array.
 *
 * @details Appends @c item, reallocating with one and a half times the capacity
 * and copying the existing elements when the array is full.
 *
 * @pre @c arena, @c darray, and @c item must be valid and cannot be
 * `null`.
 *
 * @param arena The arena to allocate the dynamic array from.
 * @param darray The dynamic array to append to.
 * @param item The item to append to the dynamic array.
 *
 * @see \ref da__grow(), \ref arena_alloc().
 */
#define da_append(arena, darray, item)                                         \
  do {                                                                         \
    htils_assert(arena != null && "Arena cannot be null.");                    \
    htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                               \
    da__grow(arena, darray);                                                   \
    (darray)[da__hdr(darray)->len++] = (item);                                 \
  } while (0)

//
//
//

/**
 * @brief Inserts an item into a dynamic array at an index.
 *
 * @details Captures @c item before the array is touched, so it may read any
 * element of the same array. Grows the array when it is full, shifts the
 * elements from @c idx onward one place right, then writes the captured item at
 * @c idx. Passing \ref da_len() as @c idx appends.
 *
 * @note `__auto_type` needs GCC or Clang; the tree is built as `gnu11` anyway.
 *
 * @pre
 * - @c arena and @c darray must be valid and cannot be `null`.
 * - @c idx must be less than or equal to the array's length.
 *
 * @param arena The arena to allocate the dynamic array from.
 * @param darray The dynamic array to insert into.
 * @param idx The index to insert at, counted from 0.
 * @param item The item to insert, evaluated once.
 *
 * @see \ref da_append(), \ref da_remove_at().
 */
#define da_insert(arena, darray, idx, item)                                    \
  do {                                                                         \
    htils_assert(arena != null && "Arena cannot be null.");                    \
    htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                               \
    u64 _index = (u64)(idx);                                                   \
    u64 _len = da_len(darray);                                                 \
    htils_assert(_index <= _len && "Index out of bounds.");                    \
                                                                               \
    htils_auto _item = (item);                                                 \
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

//
//
//

/**
 * @brief Removes the item at an index from a dynamic array.
 *
 * @details Shifts the elements after @c idx one place left and decrements the
 * length. The vacated last slot keeps its old bytes.
 *
 * @pre
 * - @c darray must be valid and cannot be `null`.
 * - @c idx must be less than the array's length.
 *
 * @param darray The dynamic array to remove from.
 * @param idx The index to remove, counted from 0.
 *
 * @see \ref da_insert(), \ref da_pop().
 */
#define da_remove_at(darray, idx)                                              \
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

//
//
//

/**
 * @brief Pops the last item from a dynamic array.
 *
 * @details Decrements its length; does nothing when the dynamic array is empty
 * or `null`.
 *
 * @param darray The dynamic array to pop from.
 */
#define da_pop(darray)                                                         \
  do {                                                                         \
    if (darray && da__hdr(darray)->len > 0)                                    \
      da__hdr(darray)->len--;                                                  \
  } while (0)

//
//
//

/**
 * @brief Gets the last item of a dynamic array.
 *
 * @details Asserts that the dynamic array is not empty and returns its last
 * element.
 *
 * @pre @c darray must be valid and cannot be `null`.
 *
 * @param darray The dynamic array to get the last item from.
 */
#define da_last(darray)                                                        \
  (htils_assert(da__hdr(darray)->len > 0), (darray)[da__hdr(darray)->len - 1])

//
//
//

/**
 * @brief Compares a dynamic array element with a search key.
 *
 * @pre @c element and @c key must be valid and cannot be `null`.
 *
 * @param element The element to compare.
 * @param key The key passed to \ref da_find().
 *
 * @return `true` when the element matches the key, `false` otherwise.
 */
typedef b32 (*da_eq_t)(const void *element, const void *key);

//
//
//

/**
 * @brief Finds the first matching element in a raw array.
 *
 * @details Backs \ref da_find(); it exists so the macro can stay an expression.
 *
 * @pre @c eq must be valid and cannot be `null`.
 *
 * @param darray The first element; may be `null` when @c len is 0.
 * @param len The number of elements to search.
 * @param elem_size The size of one element in bytes.
 * @param key The key to pass to @c eq.
 * @param eq The equality predicate.
 *
 * @return The zero-based index of the first match, or `-1` when there is none.
 *
 * @see \ref da_find().
 */
static inline i64 da__find(const void *darray, u64 len, u64 elem_size,
                           const void *key, da_eq_t eq) {
  for (u64 i = 0; i < len; i++)
    if (eq((const u8 *)darray + i * elem_size, key))
      return (i64)i;

  return -1;
}

//
//
//

/**
 * @brief Finds the first element that matches a key.
 *
 * @details Walks the array from index 0 and returns the first index whose
 * element makes @c eq return `true`. A `null` array has no elements.
 *
 * @param darray The dynamic array to search.
 * @param key The key to pass to @c eq.
 * @param eq The equality predicate.
 *
 * @return The zero-based index of the first match, or `-1` when nothing matches
 * or the array is `null`.
 *
 * @see \ref da_len(), \ref da_eq_t.
 */
#define da_find(darray, key, eq)                                               \
  da__find((darray), da_len(darray), sizeof(*(darray)), (key), (eq))

//
//
//

/**
 * @brief Clears a dynamic array.
 *
 * @details Sets its length to 0; does nothing when the dynamic array is `null`.
 *
 * @param darray The dynamic array to clear.
 */
#define da_clear(darray)                                                       \
  do {                                                                         \
    if (darray)                                                                \
      da__hdr(darray)->len = 0;                                                \
  } while (0)

#endif // !HTILS_DARRAY
