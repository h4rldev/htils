#ifndef HTILS_DARRAY
#define HTILS_DARRAY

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

/** The size of the header of a dynamic array. */
#define DA_HEADER_SIZE                                                         \
  ((sizeof(da_header_t) + _Alignof(max_align_t) - 1) &                         \
   ~(_Alignof(max_align_t) - 1))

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

/** Gets the capacity of a dynamic array. */
#define da_cap(darray) ((darray) ? da__hdr(darray)->cap : 0)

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
 * @see \ref arena_alloc().
 */
#define da_append(arena, darray, item)                                         \
  do {                                                                         \
    htils_assert(arena != null && "Arena cannot be null.");                    \
    htils_assert(darray != null && "Darray cannot be null.");                  \
                                                                               \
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
                                                                               \
    (darray)[da__hdr(darray)->len++] = (item);                                 \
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
