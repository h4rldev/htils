/***********************************/

#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/sort.h>

/***********************************/

/** The number of elements below which a range is sorted with insertion sort. */
#define SORT_INSERTION_CUTOFF 24

/** The number of elements from which the pivot uses a ninther. */
#define SORT_NINTHER_CUTOFF 128

/** The number of out-of-place elements the partial insertion sort fixes. */
#define SORT_PARTIAL_STEPS 5

/** The maximum number of runs powersort keeps on its stack. */
#define SORT_MAX_RUNS 85

//
//
//

/**
 * @brief Swaps two elements of arbitrary size.
 *
 * @details Copies through a word-sized temporary, eight bytes at a time with a
 * four-byte fast path, which avoids alignment assumptions on the caller's
 * buffer.
 *
 * @pre @c a and @c b must be valid when @c size is greater than 0.
 *
 * @param a The first element.
 * @param b The second element.
 * @param size The size of one element in bytes.
 */
static void sort_swap(u8 *a, u8 *b, u64 size) {
  if (a == b)
    return;

  if (size == sizeof(u32)) {
    u32 wa, wb;
    memcpy(&wa, a, sizeof(u32));
    memcpy(&wb, b, sizeof(u32));
    memcpy(a, &wb, sizeof(u32));
    memcpy(b, &wa, sizeof(u32));
    return;
  }

  while (size >= sizeof(u64)) {
    u64 wa, wb;
    memcpy(&wa, a, sizeof(u64));
    memcpy(&wb, b, sizeof(u64));
    memcpy(a, &wb, sizeof(u64));
    memcpy(b, &wa, sizeof(u64));
    a += sizeof(u64);
    b += sizeof(u64);
    size -= sizeof(u64);
  }

  while (size-- > 0) {
    u8 tmp = *a;
    *a++ = *b;
    *b++ = tmp;
  }
}

//
//
//

/**
 * @brief Computes the floor of the base-two logarithm.
 *
 * @pre @c n must be greater than 0.
 *
 * @param n The value to take the logarithm of.
 *
 * @return The largest @c k with `2^k <= n`.
 */
static u32 sort_log2_floor(u64 n) {
  u32 log = 0;
  while (n > 1) {
    n >>= 1;
    log++;
  }
  return log;
}

//
//
//

/**
 * @brief Sorts a range with insertion sort.
 *
 * @details Moves each element left through its out-of-order neighbours with
 * swaps, so no temporary buffer is needed.
 *
 * @pre @c base must be valid when @c len is greater than 1.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 */
static void sort_insertion(u8 *base, u64 len, u64 size, sort_cmp_t cmp) {
  for (u64 i = 1; i < len; i++) {
    u64 j = i;
    while (j > 0 && cmp(base + j * size, base + (j - 1) * size) < 0) {
      sort_swap(base + j * size, base + (j - 1) * size, size);
      j--;
    }
  }
}

//
//
//

/**
 * @brief Finishes a nearly sorted range, or reports that it is not one.
 *
 * @details Fixes at most \ref SORT_PARTIAL_STEPS out-of-place elements with
 * insertion sort, then scans once more. Gives already partitioned results
 * their linear pass and gives up quickly on unsorted input.
 *
 * @pre @c base must be valid when @c len is greater than 1.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @return True when the range ended up sorted, false when it needs a partition.
 */
static b32 sort_partial_insertion(u8 *base, u64 len, u64 size, sort_cmp_t cmp) {
  u64 i = 1;

  for (u32 step = 0; step < SORT_PARTIAL_STEPS; step++) {
    while (i < len && cmp(base + i * size, base + (i - 1) * size) >= 0)
      i++;
    if (i == len)
      return true;

    u64 j = i;
    while (j > 0 && cmp(base + j * size, base + (j - 1) * size) < 0) {
      sort_swap(base + j * size, base + (j - 1) * size, size);
      j--;
    }
    i++;
  }

  while (i < len && cmp(base + i * size, base + (i - 1) * size) >= 0)
    i++;

  return i == len;
}

//
//
//

/**
 * @brief Orders three elements and counts how many swaps that took.
 *
 * @details Leaves the median of the three at @c b. The swap count is the
 * sortedness hint: an already ordered sample needs none.
 *
 * @pre All three indexes must be inside the same range.
 *
 * @param base The first element of the range.
 * @param a The index of the first sample.
 * @param b The index of the second sample.
 * @param c The index of the third sample.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param swaps The swap counter to increment.
 */
static void sort_median3(u8 *base, u64 a, u64 b, u64 c, u64 size,
                         sort_cmp_t cmp, u32 *swaps) {
  if (cmp(base + a * size, base + b * size) > 0) {
    sort_swap(base + a * size, base + b * size, size);
    (*swaps)++;
  }
  if (cmp(base + b * size, base + c * size) > 0) {
    sort_swap(base + b * size, base + c * size, size);
    (*swaps)++;
  }
  if (cmp(base + a * size, base + b * size) > 0) {
    sort_swap(base + a * size, base + b * size, size);
    (*swaps)++;
  }
}

//
//
//

/**
 * @brief Picks a pivot and reports whether the range looks sorted.
 *
 * @details Uses the median of three for short ranges and a ninther for long
 * ones, ordering the samples in place. A range whose samples were already in
 * order is worth a partial insertion sort before partitioning.
 *
 * @pre @c base must be valid and @c len must be greater than 1.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param likely_sorted Set to true when no sample had to move.
 *
 * @return The index of the pivot element.
 */
static u64 sort_choose_pivot(u8 *base, u64 len, u64 size, sort_cmp_t cmp,
                             b32 *likely_sorted) {
  u32 swaps = 0;

  if (len >= SORT_NINTHER_CUTOFF) {
    u64 step = len / 8;
    sort_median3(base, 0, step, 2 * step, size, cmp, &swaps);
    sort_median3(base, 3 * step, 4 * step, 5 * step, size, cmp, &swaps);
    sort_median3(base, 6 * step, 7 * step, len - 1, size, cmp, &swaps);
    sort_median3(base, step, 4 * step, 7 * step, size, cmp, &swaps);
    *likely_sorted = swaps == 0;
    return 4 * step;
  }

  sort_median3(base, 0, len / 2, len - 1, size, cmp, &swaps);
  *likely_sorted = swaps == 0;
  return len / 2;
}

//
//
//

/**
 * @brief The result of a three-way partition.
 */
typedef struct sort_split {
  u64 left_len;    /**< The number of elements below the pivot. */
  u64 right_start; /**< The index of the first element above the pivot. */
} sort_split_t;

/**
 * @brief Partitions a range into below, equal, and above the pivot.
 *
 * @details The pivot must already sit at index 0. Equal keys end in one pass
 * between the two halves and are never compared again, which is what keeps
 * duplicate-heavy input linear at each level.
 *
 * @pre @c base must be valid and @c len must be greater than 0.
 *
 * @param base The first element of the range, holding the pivot.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @return The lengths and start of the two strict sides.
 */
static sort_split_t sort_partition(u8 *base, u64 len, u64 size,
                                   sort_cmp_t cmp) {
  u64 lt = 1, i = 1, gt = len;

  while (i < gt) {
    i32 order = cmp(base + i * size, base);

    if (order < 0) {
      if (i != lt)
        sort_swap(base + i * size, base + lt * size, size);
      lt++;
      i++;
    } else if (order > 0) {
      gt--;
      if (i != gt)
        sort_swap(base + i * size, base + gt * size, size);
    } else {
      i++;
    }
  }

  // The pivot sat at index 0, ahead of the below-pivot run. Move it to the
  // start of the equal block so the array is ordered end to end.
  if (lt > 1)
    sort_swap(base, base + (lt - 1) * size, size);

  return (sort_split_t){.left_len = lt - 1, .right_start = gt};
}

//
//
//

/**
 * @brief Sifts one element down a max heap.
 *
 * @pre @c base must be valid and @c root must not be past @c end.
 *
 * @param base The first element of the heap.
 * @param root The index to sift down from.
 * @param end The index of the last heap element.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 */
static void sort_sift_down(u8 *base, u64 root, u64 end, u64 size,
                           sort_cmp_t cmp) {
  while (root * 2 + 1 <= end) {
    u64 child = root * 2 + 1;
    u64 pick = root;

    if (cmp(base + pick * size, base + child * size) < 0)
      pick = child;
    if (child + 1 <= end &&
        cmp(base + pick * size, base + (child + 1) * size) < 0)
      pick = child + 1;
    if (pick == root)
      return;

    sort_swap(base + root * size, base + pick * size, size);
    root = pick;
  }
}

//
//
//

/**
 * @brief Sorts a range with heapsort.
 *
 * @details The introsort fallback: guarantees O(n log n) even when partitions
 * keep coming out badly.
 *
 * @pre @c base must be valid when @c len is greater than 1.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 */
static void sort_heapsort(u8 *base, u64 len, u64 size, sort_cmp_t cmp) {
  for (u64 start = len / 2; start > 0; start--)
    sort_sift_down(base, start - 1, len - 1, size, cmp);

  for (u64 end = len - 1; end > 0; end--) {
    sort_swap(base, base + end * size, size);
    sort_sift_down(base, 0, end - 1, size, cmp);
  }
}

//
//
//

/**
 * @brief Sorts a range with quicksort, falling back to heapsort.
 *
 * @details Recurses on the smaller side and loops on the larger one, so the
 * stack stays logarithmic. The bad-partition counter drops whenever a side is
 * under an eighth of the range; when it runs out, the rest is heapsorted.
 *
 * @pre @c base must be valid and @c len must be greater than 0.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param limit The number of bad partitions left before falling back.
 */
static void sort_introsort(u8 *base, u64 len, u64 size, sort_cmp_t cmp,
                           u32 limit) {
  while (len > SORT_INSERTION_CUTOFF) {
    if (limit == 0) {
      sort_heapsort(base, len, size, cmp);
      return;
    }

    b32 likely_sorted;
    u64 pivot = sort_choose_pivot(base, len, size, cmp, &likely_sorted);

    if (likely_sorted && sort_partial_insertion(base, len, size, cmp))
      return;

    if (pivot != 0)
      sort_swap(base, base + pivot * size, size);

    sort_split_t split = sort_partition(base, len, size, cmp);

    u64 left = split.left_len;
    u64 right = len - split.right_start;

    if ((left < right ? left : right) < len / 8)
      limit--;

    u8 *left_base = base;
    u8 *right_base = base + split.right_start * size;

    if (left < right) {
      sort_introsort(left_base, left, size, cmp, limit);
      base = right_base;
      len = right;
    } else {
      sort_introsort(right_base, right, size, cmp, limit);
      base = left_base;
      len = left;
    }
  }

  sort_insertion(base, len, size, cmp);
}

//
//
//

/**
 * @brief Handles input that is already sorted or strictly reversed.
 *
 * @details Scans adjacent pairs once. The scans bail out on the first pair
 * that is neither an ascent nor a descent, so random input costs two or three
 * comparisons. A descending run is reversed in place.
 *
 * @pre @c base must be valid when @c len is greater than 1.
 *
 * @param base The first element of the range.
 * @param len The number of elements in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @return True when the range is sorted after this, false when it needs more.
 */
static b32 sort_monotonic(u8 *base, u64 len, u64 size, sort_cmp_t cmp) {
  if (len < 2)
    return true;

  b32 ascending = true;
  b32 descending = true;

  for (u64 i = 1; i < len; i++) {
    i32 order = cmp(base + (i - 1) * size, base + i * size);
    if (order > 0)
      ascending = false;
    else if (order < 0)
      descending = false;
    if (!ascending && !descending)
      return false;
  }

  if (descending) {
    for (u64 i = 0, j = len - 1; i < j; i++, j--)
      sort_swap(base + i * size, base + j * size, size);
  }

  return true;
}

void sort_unstable(void *base, u64 len, u64 elem_size, sort_cmp_t cmp) {
  if (len < 2)
    return;

  u8 *data = base;

  if (sort_monotonic(data, len, elem_size, cmp))
    return;

  sort_introsort(data, len, elem_size, cmp, 2 * sort_log2_floor(len) + 1);
}

//
//
//

/**
 * @brief Counts a natural run and reverses it when it descends.
 *
 * @details An ascending run allows equals; a descending run is strict, so
 * reversing it preserves the relative order of equal elements.
 *
 * @pre @c base must be valid and @c len must be greater than 0.
 *
 * @param base The first element of the range.
 * @param len The number of elements left in the range.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 *
 * @return The length of the run, at least 1.
 */
static u64 sort_count_run(u8 *base, u64 len, u64 size, sort_cmp_t cmp) {
  if (len < 2)
    return len;

  u64 run = 2;

  if (cmp(base + size, base) < 0) {
    while (run < len && cmp(base + run * size, base + (run - 1) * size) < 0)
      run++;
    for (u64 i = 0, j = run - 1; i < j; i++, j--)
      sort_swap(base + i * size, base + j * size, size);
  } else {
    while (run < len && cmp(base + run * size, base + (run - 1) * size) >= 0)
      run++;
  }

  return run;
}

//
//
//

/**
 * @brief Extends a sorted prefix with binary insertion sort.
 *
 * @details Searches each remaining element's place in the sorted prefix and
 * shifts the tail right with `memmove`. Ties insert after the equal prefix
 * elements, which keeps the sort stable. The scratch element holds the
 * element being placed while its old slot is overwritten.
 *
 * @pre @c base must be valid and @c known must not be greater than @c len.
 *
 * @param base The first element of the range.
 * @param len The number of elements to sort.
 * @param known The length of the already sorted prefix.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param scratch One element of scratch space.
 */
static void sort_binary_sort(u8 *base, u64 len, u64 known, u64 size,
                             sort_cmp_t cmp, u8 *scratch) {
  for (u64 start = known; start < len; start++) {
    memcpy(scratch, base + start * size, size);

    u64 low = 0, high = start;
    while (low < high) {
      u64 mid = low + (high - low) / 2;
      if (cmp(scratch, base + mid * size) < 0)
        high = mid;
      else
        low = mid + 1;
    }

    memmove(base + (low + 1) * size, base + low * size, (start - low) * size);
    memcpy(base + low * size, scratch, size);
  }
}

//
//
//

/**
 * @brief Merges two adjacent sorted runs.
 *
 * @details Copies the smaller run to @c scratch and merges it back, so the
 * scratch buffer never needs more than half of the array. Equal elements take
 * the left run first, which keeps the merge stable.
 *
 * @pre Both runs must be sorted and @c scratch must hold `min(n1, n2)`
 * elements.
 *
 * @param base The first element of the left run.
 * @param n1 The length of the left run.
 * @param n2 The length of the right run.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param scratch The scratch buffer.
 */
static void sort_merge(u8 *base, u64 n1, u64 n2, u64 size, sort_cmp_t cmp,
                       u8 *scratch) {
  u8 *right = base + n1 * size;

  if (n1 <= n2) {
    memcpy(scratch, base, n1 * size);

    u64 i = 0, j = 0, out = 0;
    while (i < n1 && j < n2) {
      if (cmp(right + j * size, scratch + i * size) < 0) {
        memcpy(base + out * size, right + j * size, size);
        j++;
      } else {
        memcpy(base + out * size, scratch + i * size, size);
        i++;
      }
      out++;
    }
    while (i < n1) {
      memcpy(base + out * size, scratch + i * size, size);
      i++;
      out++;
    }
    return;
  }

  memcpy(scratch, right, n2 * size);

  u64 i = n1, j = n2, out = n1 + n2;
  while (i > 0 && j > 0) {
    out--;
    if (cmp(scratch + (j - 1) * size, base + (i - 1) * size) < 0) {
      memcpy(base + out * size, base + (i - 1) * size, size);
      i--;
    } else {
      memcpy(base + out * size, scratch + (j - 1) * size, size);
      j--;
    }
  }
  while (j > 0) {
    out--;
    memcpy(base + out * size, scratch + (j - 1) * size, size);
    j--;
  }
}

//
//
//

/**
 * @brief Computes the powersort node power between two adjacent runs.
 *
 * @details Emulates `a/n` and `b/n` one bit at a time for the two run
 * midpoints and stops at the first bit where they differ, which is the depth
 * of the node that joins them in the conceptual merge tree.
 *
 * @pre @c n1 and @c n2 must be greater than 0 and their total must not exceed
 * @c total.
 *
 * @param s1 The start index of the first run.
 * @param n1 The length of the first run.
 * @param n2 The length of the second run.
 * @param total The length of the whole array.
 *
 * @return The node power of the join.
 */
static u32 sort_node_power(u64 s1, u64 n1, u64 n2, u64 total) {
  u32 power = 0;
  u64 a = 2 * s1 + n1;
  u64 b = a + n1 + n2;

  for (;;) {
    power++;
    if (a >= total) {
      a -= total;
      b -= total;
    } else if (b >= total) {
      break;
    }
    a <<= 1;
    b <<= 1;
  }

  return power;
}

//
//
//

/**
 * @brief Computes the minimum run length for powersort.
 *
 * @details Every natural run shorter than this is extended with binary
 * insertion sort, so merged runs stay near a power of two.
 *
 * @pre @c n must be greater than 0.
 *
 * @param n The number of elements left to sort.
 *
 * @return A minimum run length between 32 and 64, or @c n when it is smaller.
 */
static u64 sort_minrun(u64 n) {
  u64 extra = 0;

  while (n >= 64) {
    extra |= n & 1;
    n >>= 1;
  }

  return n + extra;
}

//
//
//

/**
 * @brief A run held on the powersort stack.
 */
typedef struct sort_run {
  u64 start; /**< The start index of the run in the array. */
  u64 len;   /**< The length of the run. */
  u32 power; /**< The node power of the join above the run. */
} sort_run_t;

/**
 * @brief Merges runs @c i and @c i + 1 and slides the stack down.
 *
 * @pre @c i must be less than the stack size minus one.
 *
 * @param base The first element of the array.
 * @param runs The run stack.
 * @param count The number of runs on the stack.
 * @param i The lower run to merge.
 * @param size The size of one element in bytes.
 * @param cmp The comparator to order elements with.
 * @param scratch The merge scratch buffer.
 */
static void sort_merge_at(u8 *base, sort_run_t *runs, u64 *count, u64 i,
                          u64 size, sort_cmp_t cmp, u8 *scratch) {
  sort_merge(base + runs[i].start * size, runs[i].len, runs[i + 1].len, size,
             cmp, scratch);

  runs[i].len += runs[i + 1].len;
  if (i + 2 < *count)
    runs[i + 1] = runs[i + 2];
  (*count)--;
}

//
//
//

void sort_stable(arena_t *arena, void *base, u64 len, u64 elem_size,
                 sort_cmp_t cmp) {
  if (len < 2)
    return;

  u8 *data = base;
  u64 minrun = sort_minrun(len);
  u8 *scratch = arena_alloc(arena, u8, (len / 2) * elem_size);
  sort_run_t runs[SORT_MAX_RUNS];
  u64 count = 0;
  u64 pos = 0;

  while (pos < len) {
    u64 remaining = len - pos;
    u64 run = sort_count_run(data + pos * elem_size, remaining, elem_size, cmp);

    if (run < minrun) {
      u64 target = remaining < minrun ? remaining : minrun;
      sort_binary_sort(data + pos * elem_size, target, run, elem_size, cmp,
                       scratch);
      run = target;
    }

    if (count > 0) {
      u32 power =
          sort_node_power(runs[count - 1].start, runs[count - 1].len, run, len);
      while (count > 1 && runs[count - 2].power > power)
        sort_merge_at(data, runs, &count, count - 2, elem_size, cmp, scratch);
      runs[count - 1].power = power;
    }

    runs[count].start = pos;
    runs[count].len = run;
    runs[count].power = 0;
    count++;
    pos += run;
  }

  while (count > 1) {
    u64 i = count - 2;
    if (i > 0 && runs[i - 1].len < runs[i + 1].len)
      i--;
    sort_merge_at(data, runs, &count, i, elem_size, cmp, scratch);
  }
}
