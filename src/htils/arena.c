/***********************************/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>

#ifdef HTILS_THREAD_SAFE
#include <stdatomic.h>

#include <htils/atomic_types.h>
#include <htils/thread.h>
#endif

/***********************************/

#define MIN(a, b) ((a < b) ? a : b)
#define MAX(a, b) ((a > b) ? a : b)

/**
 * @brief Aligns @c num to a power of 2.
 *
 * @details Adds @c pow - 1, then masks off the low bits.
 *
 * @param num The number to align.
 * @param pow The power of 2 to align to, which must itself be a power of 2.
 */
#define ALIGN_POW2(num, pow)                                                   \
  (((u64)(num) + ((u64)(pow) - 1)) & (~((u64)(pow) - 1)))

/** The alignment of an arena, which is the alignment of max_align_t. */
#define ARENA_ALIGNMENT HTILS_ALIGNMENT

/** Cached system page size, set on first use. */
static u32 page_size_cache = 0;

#if defined(__linux__) || defined(__APPLE__)

/***********************************/

#include <sys/mman.h>
#include <unistd.h>

/***********************************/

/**
 * @brief Gets the page size of the system.
 *
 * @details Reads `sysconf(_SC_PAGESIZE)` on the first call and caches it.
 *
 * @return The page size of the system.
 */
static u32 get_page_size(void) {
  if (page_size_cache == 0)
    page_size_cache = (u32)sysconf(_SC_PAGESIZE);

  return page_size_cache;
}

//
//
//

/**
 * @brief Reserves a chunk of memory from the system.
 *
 * @details Creates a private, anonymous mapping with no access rights using
 * `mmap()`.
 *
 * @param size The size of the chunk to reserve.
 *
 * @return A pointer to the reserved memory.
 */
static void *mem_reserve(u64 size) {
  htils_assert(size > 0 && "Size must be greater than 0.");

  void *ret = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  htils_assert(ret != MAP_FAILED && "Failed to reserve memory.");
  return ret;
}

//
//
//

/**
 * @brief Releases a chunk of memory from the system.
 *
 * @details Unmaps the @c size bytes at @c ptr with `munmap()`.
 *
 * @param ptr The pointer to the memory to release.
 * @param size The size of the memory to release.
 *
 * @return True if the memory was released, false otherwise.
 */
static b32 mem_release(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  return (i32)munmap(ptr, size) == 0;
}

//
//
//

/**
 * @brief Commits a chunk of memory to the system.
 *
 * @details Makes the @c size bytes at @c ptr readable and writable with
 * `mprotect()`.
 *
 * @param ptr The pointer to the memory to commit.
 * @param size The size of the memory to commit.
 *
 * @return True if the memory was committed, false otherwise.
 */
static b32 mem_commit(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");
  return (i32)mprotect(ptr, size, PROT_READ | PROT_WRITE) == 0;
}

//
//
//

/**
 * @brief Decommits a chunk of memory from the system.
 *
 * @details Removes the protections with `mprotect()`, then marks the range as
 * unneeded heap with `madvise()`. Linux drops the pages immediately with
 * `MADV_DONTNEED`; macOS only treats it as an access hint, so it uses
 * `MADV_FREE`, which lets the kernel reclaim the pages. Both release the
 * memory, but macOS may do so lazily and does not guarantee zeroed contents
 * afterwards.
 *
 * @param ptr The pointer to the memory to decommit.
 * @param size The size of the memory to decommit.
 *
 * @return True if the memory was decommitted, false otherwise.
 */
static b32 mem_decommit(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  i32 ret = mprotect(ptr, size, PROT_NONE);
  htils_assert(ret == 0 && "Failed to decommit memory, mprotect failed.");

#if defined(__APPLE__)
  return (i32)madvise(ptr, size, MADV_FREE) == 0;
#else
  return (i32)madvise(ptr, size, MADV_DONTNEED) == 0;
#endif
}

#elif defined(_WIN32)

/***********************************/

#include <windows.h>

/***********************************/

/**
 * @brief Gets the page size of the system.
 *
 * @details Reads the `dwPageSize` field of `GetSystemInfo()` on the first call
 * and caches it.
 *
 * @return The page size of the system.
 */
static u32 get_page_size(void) {
  if (page_size_cache == 0) {
    SYSTEM_INFO sys_info;
    GetSystemInfo(&sys_info);
    page_size_cache = (u32)sys_info.dwPageSize;
  }
  return page_size_cache;
}

//
//
//

/**
 * @brief Reserves a chunk of memory from the system.
 *
 * @details Reserves @c size bytes of virtual address space with
 * `VirtualAlloc()`.
 *
 * @param size The size of the chunk to reserve.
 *
 * @return A pointer to the reserved memory.
 */
static void *mem_reserve(u64 size) {
  htils_assert(size > 0 && "Size must be greater than 0.");

  void *ret = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
  htils_assert(ret != NULL && "Failed to reserve memory, VirtualAlloc failed.");
  return ret;
}

//
//
//

/**
 * @brief Releases a chunk of memory from the system.
 *
 * @details Releases the virtual address space of @c ptr with `VirtualFree()`.
 *
 * @param ptr The pointer to the memory to release.
 * @param size The size of the memory to release.
 *
 * @note @c size is unused on Windows; it is kept for API compatibility.
 *
 * @return True if the memory was released, false otherwise.
 */
static b32 mem_release(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");

  (void)size;
  return (i32)VirtualFree(ptr, 0, MEM_RELEASE) != 0;
}

//
//
//

/**
 * @brief Commits a chunk of memory to the system.
 *
 * @details Commits @c size bytes of the virtual address space of @c ptr with
 * `VirtualAlloc()`.
 *
 * @param ptr The pointer to the memory to commit.
 * @param size The size of the memory to commit.
 *
 * @return True if the memory was committed, false otherwise.
 */
static b32 mem_commit(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  void *ret = VirtualAlloc(ptr, (SIZE_T)size, MEM_COMMIT, PAGE_READWRITE);
  return ret != NULL;
}

//
//
//

/**
 * @brief Decommits a chunk of memory from the system.
 *
 * @details Decommits @c size bytes of virtual address space with
 * `VirtualFree()`, which requires the size for `MEM_DECOMMIT`; only
 * `MEM_RELEASE` takes zero.
 *
 * @param ptr The pointer to the memory to decommit.
 * @param size The size of the memory to decommit.
 *
 * @return True if the memory was decommitted, false otherwise.
 */
static b32 mem_decommit(void *ptr, u64 size) {
  htils_assert(ptr != null && "Pointer cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  return VirtualFree(ptr, (SIZE_T)size, MEM_DECOMMIT) != 0;
}

#else
#error "Unsupported platform."
#endif

//
//
//

#ifndef HTILS_THREAD_SAFE

/** The base position of an arena. */
#define ARENA_BASE_POS (sizeof(arena_t))

arena_t *arena_new(u64 reserve_size, u64 commit_size) {
  u32 page_size = get_page_size();

  htils_assert(page_size > 0 && "Failed to get page size.");
  htils_assert(reserve_size > 0 && "Reserve size must be greater than 0.");
  htils_assert(commit_size > 0 && "Commit size must be greater than 0.");
  htils_assert(reserve_size > commit_size &&
               "Commit size cannot be greater than reserve size.");

  reserve_size = ALIGN_POW2(reserve_size, page_size);
  commit_size = ALIGN_POW2(commit_size, page_size);

  struct arena *arena = mem_reserve(ARENA_BASE_POS + reserve_size);
  htils_assert(mem_commit(arena, commit_size) && "Failed to commit memory.");

  arena->reserved = reserve_size;
  arena->committed = commit_size;
  arena->pos = ARENA_BASE_POS;
  arena->commit_pos = commit_size;
  arena->peak = 0;

  return arena;
}

void arena_free(arena_t *arena) {
  htils_assert(arena && "Arena cannot be null.");
  htils_assert(mem_release(arena, arena->reserved + ARENA_BASE_POS) &&
               "Failed to release arena.");
}

void *__arena_alloc(struct arena *arena, u64 size) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  u64 pos_aligned = ALIGN_POW2(arena->pos, ARENA_ALIGNMENT);
  u64 new_pos = pos_aligned + size;

  htils_assert(new_pos <= arena->reserved + ARENA_BASE_POS && "Arena is full.");

  if (new_pos > arena->commit_pos) {
    u64 chunk_size = arena->committed;
    u64 chunks_needed =
        (new_pos - arena->commit_pos + chunk_size - 1) / chunk_size;
    u64 new_commit_pos = arena->commit_pos + chunks_needed * chunk_size;
    u64 limit = arena->reserved + ARENA_BASE_POS;
    new_commit_pos = new_commit_pos > limit ? limit : new_commit_pos;

    u8 *mem = (u8 *)arena + arena->commit_pos;
    u64 commit_size = new_commit_pos - arena->commit_pos;

    htils_assert(mem_commit(mem, commit_size) &&
                 "Failed to commit new memory.");

    arena->commit_pos = new_commit_pos;
  }

  arena->pos = new_pos;
  u64 used = new_pos - ARENA_BASE_POS;
  if (used > arena->peak)
    arena->peak = used;

  u8 *out = (u8 *)arena + pos_aligned;
  return (void *)out;
}

void __arena_dealloc(struct arena *arena, u64 size) {
  htils_assert(arena != null && "Arena cannot be null.");

  size = MIN(size, arena->pos - ARENA_BASE_POS);
  arena->pos -= size;
}

void arena_dealloc_to(arena_t *arena, u64 pos) {
  htils_assert(arena && "Arena cannot be null.");

  u64 size = pos < arena->pos ? arena->pos - pos : ARENA_BASE_POS;
  __arena_dealloc(arena, size);
}

temp_arena_t temp_arena_new(arena_t *arena) {
  htils_assert(arena != null && "Arena cannot be null.");
  return (temp_arena_t){.arena = arena, .start_pos = arena->pos};
}

void temp_arena_free(temp_arena_t temp) {
  htils_assert(temp.arena != null && "Arena cannot be null.");
  arena_dealloc_to(temp.arena, temp.start_pos);
}

#else

/** The base position of an arena. */
#define ARENA_BASE_POS (sizeof(arena_t))

arena_t *arena_new(u64 reserve_size, u64 commit_size) {
  u32 page_size = get_page_size();

  htils_assert(page_size > 0 && "Failed to get page size.");
  htils_assert(reserve_size > 0 && "Reserve size must be greater than 0.");
  htils_assert(commit_size > 0 && "Commit size must be greater than 0.");
  htils_assert(reserve_size > commit_size &&
               "Commit size cannot be greater than reserve size.");

  reserve_size = ALIGN_POW2(reserve_size, page_size);
  commit_size = ALIGN_POW2(commit_size, page_size);

  struct arena *arena = mem_reserve(ARENA_BASE_POS + reserve_size);
  htils_assert(mem_commit(arena, commit_size) && "Failed to commit memory.");

  arena->reserved = reserve_size;
  arena->committed = commit_size;
  atomic_store(&arena->pos, ARENA_BASE_POS);
  arena->commit_pos = commit_size;
  atomic_init(&arena->peak, 0);
  htils_assert(htils_mutex_init(&arena->commit_mtx) &&
               "Failed to initialize arena mutex.");

  return arena;
}

void arena_free(arena_t *arena) {
  htils_assert(arena && "Atomic arena cannot be null.");
  htils_mutex_destroy(&arena->commit_mtx);
  htils_assert(mem_release(arena, arena->reserved + ARENA_BASE_POS) &&
               "Failed to release arena.");
}

void *__arena_alloc(struct arena *arena, u64 size) {
  htils_assert(arena && "Atomic arena cannot be null.");
  htils_assert(size > 0 && "Size must be greater than 0.");

  u64 old_pos, new_pos;
  do {
    old_pos = atomic_load(&arena->pos);
    u64 aligned = ALIGN_POW2(old_pos, ARENA_ALIGNMENT);
    new_pos = aligned + size;
    htils_assert(new_pos <= arena->reserved + ARENA_BASE_POS &&
                 "Arena is full.");
  } while (!atomic_compare_exchange_weak(&arena->pos, &old_pos, new_pos));

  u64 used = new_pos - ARENA_BASE_POS;
  u64 peak = atomic_load(&arena->peak);
  while (used > peak)
    if (atomic_compare_exchange_weak(&arena->peak, &peak, used))
      break;

  if (new_pos > arena->commit_pos) {
    htils_mutex_lock(&arena->commit_mtx);
    if (new_pos > arena->commit_pos) {
      u64 chunk_size = arena->committed;
      u64 chunks_needed =
          (new_pos - arena->commit_pos + chunk_size - 1) / chunk_size;
      u64 new_commit_pos = arena->commit_pos + chunks_needed * chunk_size;
      if (new_commit_pos > arena->reserved + ARENA_BASE_POS)
        new_commit_pos = arena->reserved + ARENA_BASE_POS;

      u8 *mem = (u8 *)arena + arena->commit_pos;
      u64 commit_size = new_commit_pos - arena->commit_pos;

      htils_assert(mem_commit(mem, commit_size) &&
                   "Failed to commit new memory.");

      arena->commit_pos = new_commit_pos;
    }
    htils_mutex_unlock(&arena->commit_mtx);
  }

  u8 *out = (u8 *)arena + ALIGN_POW2(old_pos, ARENA_ALIGNMENT);
  return (void *)out;
}

void __arena_dealloc(arena_t *arena, u64 size) {
  htils_assert(arena && "Atomic arena cannot be null.");
  u64 current_pos = atomic_load(&arena->pos);
  size = (size < current_pos - ARENA_BASE_POS) ? size
                                               : current_pos - ARENA_BASE_POS;
  atomic_store(&arena->pos, current_pos - size);
}

void arena_dealloc_to(arena_t *arena, u64 pos) {
  htils_assert(arena && "Atomic arena cannot be null.");
  u64 current_pos = atomic_load(&arena->pos);
  u64 size = (pos < current_pos) ? current_pos - pos : ARENA_BASE_POS;
  __arena_dealloc(arena, size);
}

temp_arena_t temp_arena_new(arena_t *arena) {
  htils_assert(arena && "Atomic arena cannot be null.");
  return (temp_arena_t){.arena = arena, .start_pos = atomic_load(&arena->pos)};
}

void temp_arena_free(temp_arena_t temp) {
#ifndef HTILS_THREAD_SAFE
  htils_assert(temp.arena != null && "Arena cannot be null.");
#else
  htils_assert(temp.arena && "Atomic arena cannot be null.");
#endif
  arena_dealloc_to(temp.arena, temp.start_pos);
}

#endif

void *__arena_alloc_zeroed(struct arena *arena, u64 size) {
  void *ptr = __arena_alloc(arena, size);
  if (ptr)
    memset(ptr, 0, size);
  return ptr;
}

void arena_clear(arena_t *arena) {
#ifndef HTILS_THREAD_SAFE
  htils_assert(arena && "Arena cannot be null.");
#else
  htils_assert(arena && "Atomic arena cannot be null.");
#endif
  arena_dealloc_to(arena, ARENA_BASE_POS);

  u64 decommit_from = arena->committed;
  u64 decommit_size =
      arena->commit_pos > decommit_from ? arena->commit_pos - decommit_from : 0;
  if (decommit_size == 0)
    return;

#ifdef HTILS_THREAD_SAFE
  htils_mutex_lock(&arena->commit_mtx);
  decommit_size =
      arena->commit_pos > decommit_from ? arena->commit_pos - decommit_from : 0;
#endif

  if (decommit_size > 0) {
    mem_decommit((u8 *)arena + decommit_from, decommit_size);
    arena->commit_pos = decommit_from;
  }

#ifdef HTILS_THREAD_SAFE
  htils_mutex_unlock(&arena->commit_mtx);
#endif
}

arena_stats_t arena_get_stats(arena_t *arena) {
#ifndef HTILS_THREAD_SAFE
  htils_assert(arena && "Arena cannot be null.");
#else
  htils_assert(arena && "Atomic arena cannot be null.");
#endif

  arena_stats_t stats;
  stats.reserved = arena->reserved;

#ifndef HTILS_THREAD_SAFE
  stats.committed = arena->commit_pos;
  stats.used = arena->pos - ARENA_BASE_POS;
  stats.peak = arena->peak;
#else
  htils_mutex_lock(&arena->commit_mtx);
  stats.committed = arena->commit_pos;
  htils_mutex_unlock(&arena->commit_mtx);
  stats.used = atomic_load(&arena->pos) - ARENA_BASE_POS;
  stats.peak = atomic_load(&arena->peak);
#endif

  if (stats.peak < stats.used)
    stats.peak = stats.used;

  return stats;
}

void arena_print_stats(arena_t *arena) {
  arena_stats_t stats = arena_get_stats(arena);
  fprintf(
      stderr, "arena: reserved %llu, committed %llu, used %llu, peak %llu\n",
      (unsigned long long)stats.reserved, (unsigned long long)stats.committed,
      (unsigned long long)stats.used, (unsigned long long)stats.peak);
}
