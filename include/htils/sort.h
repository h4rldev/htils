#ifndef HTILS_SORT_H
#define HTILS_SORT_H

/**
 * @file sort.h
 * @brief In-place sorting of contiguous arrays, unstable or stable.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/darray.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief A comparison function for sorting.
 *
 * @details Matches the shape of the comparator that <a
 * href="https://en.cppreference.com/w/c/algorithm/qsort"
 * target="_blank">qsort()</a> takes: it receives pointers to two elements and
 * returns a negative value when the first sorts before the second, zero when
 * they compare equal, and a positive value otherwise. To keep a sort stable,
 * the comparator must be a strict weak ordering.
 *
 * @see \ref sort_unstable(), \ref sort_stable()
 */
typedef i32 (*sort_cmp_t)(const void *a, const void *b);

//
//
//

/**
 * @brief Sorts an array in place, without preserving the order of equal
 * elements.
 *
 * @details Runs a pdqsort-shaped introsort: insertion sort below 24 elements,
 * a median-of-three or ninther pivot, a three-way partition that skips equal
 * keys in one pass, a bad-partition counter, and a heapsort fallback that
 * bounds the whole sort at O(n log n). Already sorted and reversed input are
 * detected up front and finish in linear time. Does not allocate.
 *
 * @note Not stable: equal elements may change order. Use \ref sort_stable()
 * when that matters.
 *
 * @pre
 * - @c base must be valid and cannot be `null` when @c len is greater than 1.
 * - @c elem_size must be greater than 0.
 * - @c cmp must be valid and cannot be `null` when @c len is greater than 1.
 *
 * @param base The first element of the array.
 * @param len The number of elements in the array.
 * @param elem_size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @see \ref sort_stable(), \ref da_sort()
 */
void sort_unstable(void *base, u64 len, u64 elem_size, sort_cmp_t cmp);

//
//
//

/**
 * @brief Sorts an array in place, preserving the order of equal elements.
 *
 * @details Runs a powersort merge: natural ascending and strictly descending
 * runs, short runs extended with binary insertion sort, and a node-power merge
 * policy over a run stack. The merge scratch buffer is one arena allocation of
 * half the array, and merges copy only the smaller of the two runs into it.
 *
 * @note Stable: equal elements keep their relative order.
 * @note Allocates from @c arena and never frees; the arena must outlive the
 * call. Use \ref sort_unstable() when the extra memory is not wanted.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c base must be valid and cannot be `null` when @c len is greater than 1.
 * - @c elem_size must be greater than 0.
 * - @c cmp must be valid and cannot be `null` when @c len is greater than 1.
 *
 * @param arena The \ref arena to allocate the scratch buffer from.
 * @param base The first element of the array.
 * @param len The number of elements in the array.
 * @param elem_size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @see \ref sort_unstable(), \ref da_sort_stable()
 */
void sort_stable(arena_t *arena, void *base, u64 len, u64 elem_size,
                 sort_cmp_t cmp);

//
//
//

/**
 * @brief Sorts a dynamic array in place, without preserving equal elements.
 *
 * @details Expands to \ref sort_unstable() with the length from \ref da_len()
 * and the element size from `sizeof(*(darray))`. Does nothing for a `null` or
 * single-element array.
 *
 * @pre @c cmp must be valid and cannot be `null` when the array holds two or
 * more elements.
 *
 * @param darray The dynamic array to sort.
 * @param cmp The comparator to order elements with.
 *
 * @see \ref sort_unstable(), \ref da_sort_stable()
 */
#define da_sort(darray, cmp)                                                   \
  sort_unstable((darray), da_len(darray), sizeof(*(darray)), (cmp))

//
//
//

/**
 * @brief Sorts a dynamic array in place, preserving equal elements.
 *
 * @details Expands to \ref sort_stable() with the length from \ref da_len()
 * and the element size from `sizeof(*(darray))`. Does nothing for a `null` or
 * single-element array.
 *
 * @pre @c cmp must be valid and cannot be `null` when the array holds two or
 * more elements.
 *
 * @param arena The \ref arena to allocate the sort scratch buffer from.
 * @param darray The dynamic array to sort.
 * @param cmp The comparator to order elements with.
 *
 * @see \ref sort_stable(), \ref da_sort()
 */
#define da_sort_stable(arena, darray, cmp)                                     \
  sort_stable((arena), (darray), da_len(darray), sizeof(*(darray)), (cmp))

//
//
//

/**
 * @brief Compares two elements of a dynamic array of \ref string pointers.
 *
 * @details Dereferences both elements and hands them to \ref stringcmpl(), so
 * it can be used with \ref da_sort() and \ref da_sort_stable().
 *
 * @pre @c a and @c b must be valid and cannot be `null`.
 *
 * @param a A pointer to a \ref string pointer.
 * @param b A pointer to a \ref string pointer.
 *
 * @return The result of \ref stringcmpl() on the two pointed-to strings.
 */
static inline i32 string__cmp_ptr(const void *a, const void *b) {
  return stringcmpl(*(string *const *)a, *(string *const *)b);
}

//
//
//

/**
 * @brief Sorts a dynamic array of \ref string pointers by contents.
 *
 * @details Expands to \ref da_sort() with \ref string__cmp_ptr() as the
 * comparator.
 *
 * @param darray The dynamic array of \ref string pointers to sort.
 *
 * @see \ref stringcmpl(), \ref string_darray_sort_stable()
 */
#define string_darray_sort(darray) da_sort((darray), string__cmp_ptr)

//
//
//

/**
 * @brief Sorts a dynamic array of \ref string pointers by contents, stably.
 *
 * @details Expands to \ref da_sort_stable() with \ref string__cmp_ptr() as
 * the comparator.
 *
 * @param arena The \ref arena to allocate the sort scratch buffer from.
 * @param darray The dynamic array of \ref string pointers to sort.
 *
 * @see \ref stringcmpl(), \ref string_darray_sort()
 */
#define string_darray_sort_stable(arena, darray)                               \
  da_sort_stable((arena), (darray), string__cmp_ptr)

#endif // !HTILS_SORT_H
