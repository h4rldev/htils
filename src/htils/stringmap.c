/***********************************/

#include <stdint.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/string.h>
#include <htils/stringmap.h>

/***********************************/

#define DEFAULT_CAPACITY 16

/**
 * @brief Hashes @c key into an index.
 *
 * @details Uses the FNV-1a algorithm.
 *
 * @pre
 * - @c key must be valid and cannot be `null`.
 * - @c key must not be empty.
 *
 * @param key The key to hash.
 *
 * @return The FNV-1a hash of @c key.
 */
static u64 hash_key(const string *key) {
  htils_assert(key != null && "Key cannot be null.");
  htils_assert(key->len > 0 && "Key cannot be empty.");

  u64 hash = 14695981039346656037ULL; // FNV-1a

  for (u64 i = 0; i < key->len; i++) {
    hash ^= key->base[i];
    hash *= 1099511628211ULL; // FNV-1a
  }

  return hash;
}

//
//
//

/**
 * @brief Inserts a key-value pair into the \ref stringmap directly.
 *
 * @details Hashes the key and probes forward to the first non-occupied entry,
 * then fills it. Does not look for an existing key and does not update the
 * dead-entry count; the callers handle both.
 *
 * @pre
 * - @c map, @c key, and @c value must be valid and cannot be `null`.
 * - @c vsize must be greater than 0 and is the explicit size of @c value,
 *   which is a `void *` and so carries no size of its own.
 *
 * @param map The \ref stringmap to insert into.
 * @param key The key to insert.
 * @param value The value to insert.
 * @param vsize The size of @c value in bytes.
 */
static void sm_insert_direct(stringmap_t *map, const string *key, void *value,
                             u64 vsize) {
  u64 idx = hash_key(key) % map->capacity;
  for (;;) {
    stringmap_entry_t *entry = &map->entries[idx];
    if (entry->state != OCCUPIED) {
      entry->key = (string *)key;
      entry->value = value;
      entry->vsize = vsize;
      entry->state = OCCUPIED;
      map->count++;
      return;
    }
    idx = (idx + 1) % map->capacity;
  }
}

//
//
//

/**
 * @brief Grows a \ref stringmap when it is too small.
 *
 * @details Doubles the capacity, allocates a new entry table with \ref
 * arena_alloc_zeroed(), reinserts every occupied entry, and resets the dead
 * count.
 *
 * @pre @c map must be valid and cannot be `null`.
 *
 * @param map The \ref stringmap to grow.
 */
static void sm_grow(stringmap_t *map) {
  htils_assert(map && "stringmap cannot be null.");

  u64 old_capacity = map->capacity;
  stringmap_entry_t *old_entries = map->entries;

  map->count = 0;
  map->capacity *= 2;
  map->entries =
      arena_alloc_zeroed(map->arena, stringmap_entry_t, map->capacity);

  for (u64 i = 0; i < map->capacity; i++)
    map->entries[i].state = EMPTY;

  for (u64 i = 0; i < old_capacity; i++)
    if (old_entries[i].state == OCCUPIED)
      sm_insert_direct(map, old_entries[i].key, old_entries[i].value,
                       old_entries[i].vsize);

  map->dead_entries = 0;
}

//
//
//

stringmap_t *sm_new(arena_t *arena, const u64 capacity) {
  htils_assert(arena != null && "Arena cannot be null.");

  stringmap_t *map = arena_alloc(arena, stringmap_t, 1);
  map->arena = arena;

  if (capacity > 0) {
    map->entries = arena_alloc(arena, stringmap_entry_t, capacity);
    map->capacity = capacity;
  } else {
    map->entries = arena_alloc(arena, stringmap_entry_t, DEFAULT_CAPACITY);
    map->capacity = DEFAULT_CAPACITY;
  }

  for (u64 i = 0; i < map->capacity; i++) {
    map->entries[i].state = EMPTY;
    map->entries[i].key = null;
  }

  map->count = 0;
  map->dead_entries = 0;

  return map;
}

stringmap_result_t __sm_insert(stringmap_t *map, const string *key,
                               const void *value, const u64 vsize) {
  htils_assert(map != null && "stringmap cannot be null.");
  htils_assert(key != null && "Key cannot be null.");

  if ((map->count + map->dead_entries) >= (map->capacity * 0.75))
    sm_grow(map);

  u64 idx = hash_key(key) % map->capacity;
  u64 first_tombstone = UINT64_MAX;

  for (;;) {
    stringmap_entry_t *entry = &map->entries[idx];
    switch (entry->state) {
    case EMPTY:
      if (first_tombstone != UINT64_MAX) {
        idx = first_tombstone;
        entry = &map->entries[idx];
        map->dead_entries--;
      }

      entry->key = string_dup(map->arena, key);
      entry->value = __arena_alloc(map->arena, vsize);
      memcpy(entry->value, value, vsize);
      entry->state = OCCUPIED;
      map->count++;
      return CREATED;

    case DEAD:
      if (first_tombstone == UINT64_MAX)
        first_tombstone = idx;
      break;
    case OCCUPIED:
      if (stringcmp(entry->key, key)) {
        if (entry->vsize >= vsize) {
          memcpy(entry->value, value, vsize);
          entry->vsize = vsize;
        } else {
          entry->value = __arena_alloc(map->arena, vsize);
          memcpy(entry->value, value, vsize);
          entry->vsize = vsize;
        }
        return UPDATED;
      }
    }
    idx = (idx + 1) % map->capacity;
  }
}

stringmap_result_t sm_kill(stringmap_t *map, const string *key) {
  htils_assert(map != null && "stringmap cannot be null.");
  htils_assert(key != null && "Key cannot be null.");
  htils_assert(key->len > 0 && "Key cannot be empty.");

  u64 idx = hash_key(key) % map->capacity;
  u64 guard = map->capacity;

  while (guard--) {
    stringmap_entry_t *entry = &map->entries[idx];
    switch (entry->state) {
    case EMPTY:
      return NOT_FOUND;
    case DEAD:
      break;
    case OCCUPIED:
      if (stringcmp(entry->key, key)) {
        entry->state = DEAD;
        entry->key = null;
        entry->value = null;
        entry->vsize = 0;
        map->dead_entries++;
        map->count--;
        return KILLED;
      }
      break;
    }
    idx = (idx + 1) % map->capacity;
  }

  return NOT_FOUND;
}

void *sm_get(stringmap_t *map, const string *key) {
  htils_assert(map != null && "stringmap cannot be null.");
  htils_assert(key != null && "Key cannot be null.");
  htils_assert(key->len > 0 && "Key cannot be empty.");

  u64 start_idx = hash_key(key) % map->capacity;
  u64 idx = start_idx;

  for (;;) {
    stringmap_entry_t *entry = &map->entries[idx];
    switch (entry->state) {
    case EMPTY:
      return null;

    case DEAD:
      break;

    case OCCUPIED:
      if (stringcmp(entry->key, key))
        return entry->value;
      break;
    }

    idx = (idx + 1) % map->capacity;
    if (idx == start_idx)
      return null;
  }
}

void sm_foreach(stringmap_t *map, sm_visit_t visit, void *userdata) {
  htils_assert(map != null && "stringmap cannot be null.");
  htils_assert(visit != null && "Visitor cannot be null.");

  for (u64 i = 0; i < map->capacity; i++) {
    stringmap_entry_t *entry = &map->entries[i];
    if (entry->state != OCCUPIED)
      continue;

    if (!visit(entry, userdata))
      return;
  }
}
