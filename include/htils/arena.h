#ifndef HTILS_ARENA_H
#define HTILS_ARENA_H

/**
 * @file arena.h
 * @brief Reserve-and-commit arena allocator that frees in bulk.
 */

/***********************************/

#ifdef HTILS_THREAD_SAFE
#include <stdatomic.h>

#include <htils/atomic_types.h>
#include <htils/thread.h>
#endif

#include <htils/basictypes.h>

/***********************************/

/**
 * @brief Converts kibibytes to bytes.
 *
 * @details Expands to `((u64)bytes << 10)`, so the result is a \ref u64.
 *
 * @param bytes The number of kibibytes.
 *
 * @return The size in bytes as a \ref u64.
 */
#define KiB(bytes) ((u64)bytes << 10)

/**
 * @brief Converts mebibytes to bytes.
 *
 * @details Expands to `((u64)bytes << 20)`, so the result is a \ref u64.
 *
 * @param bytes The number of mebibytes.
 *
 * @return The size in bytes as a \ref u64.
 */
#define MiB(bytes) ((u64)bytes << 20)

/**
 * @brief Converts gibibytes to bytes.
 *
 * @details Expands to `((u64)bytes << 30)`, so the result is a \ref u64.
 *
 * @param bytes The number of gibibytes.
 *
 * @return The size in bytes as a \ref u64.
 */
#define GiB(bytes) ((u64)bytes << 30)

//
//
//

#ifndef HTILS_THREAD_SAFE
/**
 * @brief An arena.
 */
typedef struct arena {
  u64 reserved;   /**< The size of the arena. */
  u64 committed;  /**< The size of the initially committed region. */
  u64 pos;        /**< The current position of the heap. */
  u64 commit_pos; /**< The current position of the committed heap. */
  u64 peak;       /**< The largest used size since creation. */
} arena_t;
#else
/**
 * @brief An atomic arena.
 */
typedef struct arena {
  u64 reserved;             /**< The size of the arena. */
  u64 committed;            /**< The size of the initially committed region. */
  atomic_u64 pos;           /**< The current position of the heap. */
  u64 commit_pos;           /**< The current position of the committed heap. */
  atomic_u64 peak;          /**< The largest used size since creation. */
  htils_mutex_t commit_mtx; /**< The mutex for the committed position. */
} arena_t;
#endif

//
//
//

/**
 * @brief A snapshot of an \ref arena's memory usage.
 *
 * @details All sizes are in bytes. @c reserved and @c used exclude the
 * \ref arena header, while @c committed includes it. The fields are read one at
 * a time, so a snapshot taken while another thread allocates is consistent
 * per field but not across fields.
 *
 * @see \ref arena_get_stats()
 */
typedef struct {
  u64 reserved;  /**< The usable reserve size, header excluded. */
  u64 committed; /**< The bytes currently committed, header included. */
  u64 used;      /**< The bytes currently handed out, header excluded. */
  u64 peak;      /**< The largest used size since creation. */
} arena_stats_t;

//
//
//

/**
 * @brief A temporary arena.
 */
typedef struct temp_arena {
  struct arena *arena; /**< The arena to create the temporary arena from. */
  u64 start_pos;       /**< The position to start the temporary arena from. */
} temp_arena_t;

//
//
//

/**
 * @brief Creates a new \ref arena.
 *
 * @details Reserves @c reserve_size bytes of virtual address space (plus the
 * \ref arena header) and commits the first @c commit_size bytes; both sizes
 * are rounded up to the system page size. Later allocations commit further
 * @c commit_size chunks as needed, up to the reserve. Invalid sizes, a failed
 * reserve, or a failed commit terminate the process through
 * \ref htils_assert().
 *
 * Backed by <a href="https://man7.org/linux/man-pages/man2/mmap.2.html"
 * target="_blank">mmap()</a> or <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc"
 * target="_blank">VirtualAlloc()</a>, depending on the system.
 *
 * @pre
 * - @c reserve_size must be greater than 0.
 * - @c commit_size must be greater than 0 and less than @c reserve_size.
 *
 * @param reserve_size The size of the \ref arena to reserve.
 * @param commit_size The size of the \ref arena to commit.
 *
 * @return A pointer to the new arena.
 *
 * @see <a
 * href="https://man7.org/linux/man-pages/man2/mmap.2.html"
 * target="_blank">mmap()</a>, <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc"
 * target="_blank">VirtualAlloc()</a>, \ref arena_free()
 */
arena_t *arena_new(u64 reserve_size, u64 commit_size);

//
//
//

/**
 * @brief Frees an \ref arena.
 *
 * @details Frees an \ref arena using <a
 * href="https://man7.org/linux/man-pages/man3/munmap.3p.html"
 * target="_blank">munmap()</a> or <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualfree"
 * target="_blank">VirtualFree()</a>, depending on the system. This is rarely
 * needed because the kernel usually frees these pages for you, but it is useful
 * if you use multiple arenas.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to free.
 *
 * @see <a href="https://man7.org/linux/man-pages/man3/munmap.3p.html"
 * target="_blank">munmap()</a>, <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualfree"
 * target="_blank">VirtualFree()</a>
 */
void arena_free(arena_t *arena);

//
//
//

/**
 * @brief Allocates a chunk of memory from the \ref arena.
 *
 * @details Advances the position and returns a @c size-byte chunk from the
 * committed region, committing another chunk first if the request would cross
 * it.
 *
 * @note This function is not meant to be run directly, and is called by the
 * \ref arena_alloc() macro.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c size must be greater than 0.
 *
 * @param arena The \ref arena to allocate from.
 * @param size The size of the chunk to allocate.
 *
 * @return A pointer to the allocated chunk.
 *
 * @see \ref arena_alloc()
 */
void *__arena_alloc(struct arena *arena, u64 size);

//
//
//

/**
 * @brief Allocates a chunk of zeroed memory from the \ref arena.
 *
 * @details Like \ref __arena_alloc(), with the returned chunk zeroed.
 *
 * @note This function is not meant to be run directly, and is called by the
 * \ref arena_alloc_zeroed() macro.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c size must be greater than 0.
 *
 * @param arena The \ref arena to allocate from.
 * @param size The size of the chunk to allocate.
 *
 * @return A pointer to the allocated chunk.
 *
 * @see \ref arena_alloc_zeroed()
 */
void *__arena_alloc_zeroed(struct arena *arena, u64 size);

//
//
//

/**
 * @brief Deallocates a chunk of memory from the \ref arena.
 *
 * @details Moves the position back by @c size, so the freed tail can be reused
 * by later allocations.
 *
 * @note This function is not meant to be run directly, and is called by the
 * \ref arena_dealloc() macro.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c size must be greater than 0.
 *
 * @param arena The \ref arena to deallocate from.
 * @param size The size of the chunk to deallocate.
 *
 * @see \ref arena_dealloc()
 */
void __arena_dealloc(struct arena *arena, u64 size);

//
//
//

/**
 * @brief Allocates a chunk of memory from the \ref arena.
 *
 * @details Advances the \ref arena position and returns the allocated chunk. It
 * is a macro so the caller can name the element type; committing more memory
 * when needed is handled by \ref __arena_alloc(). The total allocation is
 * `sizeof(type) * size` bytes, and `size` is an element count rather than a
 * byte count.
 *
 * @code{.c}
 * arena_t *arena = arena_new(MiB(64), MiB(1));
 * float *positions = arena_alloc(arena, float, 1024);
 * // 1024 floats, owned by the arena until arena_free()
 * @endcode
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c type must be a valid type and @c size must be greater than 0.
 *
 * @param arena The \ref arena to allocate from.
 * @param type The type of the chunk to allocate.
 * @param size The number of elements of @c type to allocate.
 *
 * @return A pointer to the allocated chunk.
 *
 * @see \ref __arena_alloc()
 */
#define arena_alloc(arena, type, size)                                         \
  __arena_alloc(arena, sizeof(type) * size);

//
//
//

/**
 * @brief Allocates a chunk of zeroed memory from the \ref arena.
 *
 * @details Advances the \ref arena position and returns the allocated chunk. It
 * is a macro so the caller can name the element type; committing more memory
 * when needed is handled by \ref __arena_alloc_zeroed(). Like \ref
 * arena_alloc(), the allocation is `sizeof(type) * size` bytes, and every byte
 * is set to zero before returning.
 *
 * @code{.c}
 * arena_t *arena = arena_new(MiB(64), KiB(64));
 *
 * i32 *zeros = arena_alloc_zeroed(arena, i32, 16);
 * // 16 i32s, all zero
 * @endcode
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c type must be a valid type and @c size must be greater than 0.
 *
 * @param arena The \ref arena to allocate from.
 * @param type The type of the chunk to allocate.
 * @param size The number of @c type elements to allocate.
 *
 * @return A pointer to the allocated chunk.
 *
 * @see \ref __arena_alloc_zeroed()
 */
#define arena_alloc_zeroed(arena, type, size)                                  \
  __arena_alloc_zeroed(arena, sizeof(type) * size);

//
//
//

/**
 * @brief Deallocates a chunk of memory from the \ref arena.
 *
 * @details Moves the \ref arena position back by `sizeof(type) * size` bytes.
 * It is a macro so the caller can name the element type; the work is done in
 * \ref __arena_dealloc(). The arena does not track individual allocations, so
 * the call must match the most recent allocation; a later allocation then
 * reuses the same bytes.
 *
 * @code{.c}
 * i32 *values = arena_alloc(arena, i32, 16);
 * // Use values here.
 *
 * arena_dealloc(arena, i32, 16);
 * // The next allocation reuses the same bytes.
 * @endcode
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c type must be a valid type and @c size must be greater than 0.
 *
 * @param arena The \ref arena to deallocate from.
 * @param type The type of the chunk to deallocate.
 * @param size The number of @c type elements to deallocate.
 *
 * @see \ref __arena_dealloc()
 */
#define arena_dealloc(arena, type, size)                                       \
  __arena_dealloc(arena, sizeof(type) * size);

//
//
//

/**
 * @brief Sets the \ref arena position to @c pos.
 *
 * @details Moves the position back to @c pos, freeing everything allocated
 * after it. Pass a position previously observed in @c arena->pos, or 0 to
 * rewind to the arena's base. A @c pos at or above the current position
 * leaves the arena unchanged. This is what \ref temp_arena_free() and
 * \ref arena_clear() are built on.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to deallocate from.
 * @param pos The position to deallocate to.
 *
 * @see \ref __arena_dealloc()
 */
void arena_dealloc_to(arena_t *arena, u64 pos);

//
//
//

/**
 * @brief Clears the \ref arena.
 *
 * @details Resets the position to the base with \ref arena_dealloc_to(), then
 * decommits everything past the initial commit. On Linux this returns the
 * pages to the OS immediately with `MADV_DONTNEED`; on macOS it uses
 * `MADV_FREE`, so the kernel may reclaim them lazily.
 *
 * @note On macOS the decommitted region is not guaranteed to be zeroed when
 * later reallocated, because `MADV_FREE` only hints that the pages may be
 * reclaimed.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to clear.
 *
 * @see \ref arena_dealloc_to()
 */
void arena_clear(arena_t *arena);

//
//
//

//
//
//

/**
 * @brief Reads an \ref arena's memory usage.
 *
 * @details @c peak is monotonic: it is not lowered by \ref __arena_dealloc()
 * or \ref arena_clear(), and it is not reset by anything.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to read.
 * @return The usage snapshot.
 * @see \ref arena_print_stats()
 */
arena_stats_t arena_get_stats(arena_t *arena);

//
//
//

/**
 * @brief Prints an \ref arena's memory usage to `stderr`.
 *
 * @details Writes one line naming the reserved, committed, used, and peak
 * sizes in bytes.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to print.
 * @see \ref arena_get_stats()
 */
void arena_print_stats(arena_t *arena);

//
//
//

/**
 * @brief Creates a new \ref temp_arena.
 *
 * @details Snapshots the arena's current position, to be restored by
 * \ref temp_arena_free().
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to create the temporary arena from.
 *
 * @return The new \ref temp_arena.
 *
 * @see \ref temp_arena_free()
 */
temp_arena_t temp_arena_new(arena_t *arena);

//
//
//

/**
 * @brief Frees a \ref temp_arena.
 *
 * @details Moves the arena back to the position captured by
 * \ref temp_arena_new().
 *
 * @pre @c temp must be valid and cannot be `null`.
 *
 * @param temp The \ref temp_arena to free.
 *
 * @see \ref temp_arena_new()
 */
void temp_arena_free(temp_arena_t temp);

#endif // !HTILS_ARENA_H
