#ifndef HTILS_STRINGMAP_H
#define HTILS_STRINGMAP_H

/**
 * @file stringmap.h
 * @brief Hash map keyed by strings.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief The state of a stringmap entry.
 */
typedef enum stringmap_entry_state {
  EMPTY,    /**< The entry is empty. */
  OCCUPIED, /**< The entry is occupied. */
  DEAD,     /**< The entry is dead. */
} stringmap_entry_state_t;

//
//
//

/**
 * @brief The result of a stringmap operation.
 */
typedef enum stringmap_result {
  CREATED, /**< The entry was created. */
  UPDATED, /**< The entry was updated. */

  NOT_FOUND, /**< The entry was not found. */
  KILLED,    /**< The entry was killed. */
} stringmap_result_t;

//
//
//

/**
 * @brief A stringmap entry.
 */
typedef struct stringmap_entry {
  string *key;                      /**< The key of the entry. */
  void *value;                      /**< The value of the entry. */
  u64 vsize;                        /**< The size of the value. */
  enum stringmap_entry_state state; /**< The state of the entry. */
} stringmap_entry_t;

//
//
//

/**
 * @brief A stringmap.
 */
typedef struct stringmap {
  arena_t *arena;             /**< The \ref arena to allocate from. */
  stringmap_entry_t *entries; /**< The entries of the \ref stringmap. */

  u64 capacity;     /**< The capacity of the \ref stringmap. */
  u64 count;        /**< The number of entries in the \ref stringmap. */
  u64 dead_entries; /**< The number of dead entries. */
} stringmap_t;

//
//
//

/** Optionally use a nullable type for stringmaps. */
#ifdef USE_NULLABLE_TYPES
typedef stringmap_t stringmap_nullable_t;
#endif

//
//
//

/**
 * @brief The visitor callback for \ref sm_foreach().
 *
 * @details Called once per occupied entry. Its `state` is always
 * `OCCUPIED`.
 *
 * @param entry The entry being visited.
 * @param userdata The opaque pointer given to \ref sm_foreach().
 *
 * @return `true` to keep walking, or `false` to stop.
 */
typedef b32 (*sm_visit_t)(const stringmap_entry_t *entry, void *userdata);

//
//
//

/**
 * @brief Initializes a new \ref stringmap.
 *
 * @details Allocates the entry table with @c capacity entries; a @c capacity
 * of 0 uses the default of `16`.
 *
 * @pre @c arena must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to allocate from.
 * @param capacity The initial number of entries for the \ref stringmap.
 *
 * @return A pointer to the new \ref stringmap.
 */
stringmap_t *sm_new(arena_t *arena, const u64 capacity);

//
//
//

/**
 * @brief Inserts @c key and @c value into the \ref stringmap.
 *
 * @details Hashes the key, duplicates it into the map, and copies @c vsize
 * bytes from @c value. An existing key is updated, and the table grows once
 * three quarters of its entries are occupied or dead.
 *
 * @note This function is not meant to be called directly; use the \ref
 * sm_insert() macro.
 *
 * @pre
 * - @c map and @c key must be valid and cannot be `null`.
 * - @c key must not be empty.
 * - @c value must be a valid pointer to at least @c vsize bytes and cannot
 *   be `null`.
 * - @c vsize must be greater than 0.
 *
 * @param map The \ref stringmap to insert into.
 * @param key The key to insert.
 * @param value The value to copy into the \ref stringmap.
 * @param vsize The size of @c value in bytes.
 *
 * @return \ref CREATED for a new key, or \ref UPDATED for an existing one.
 */
stringmap_result_t __sm_insert(stringmap_t *map, const string *key,
                               const void *value, u64 vsize);

//
//
//

/**
 * @brief Expands @c val to its pointer and pointed-to size.
 *
 * @details Expands to `(val), sizeof(*val)`, the final two arguments expected
 * by \ref __sm_insert(). @c val must point to a complete object type; the
 * stored value is a copy of that object, not the pointer itself.
 *
 * @pre @c val must be a valid pointer to a complete type and cannot be `null`.
 *
 * @param val The pointer whose value is copied.
 *
 * @see \ref sm_insert(), \ref __sm_insert().
 */
#define SM_VAL(val) (val), sizeof(*val)

//
//
//

/**
 * @brief Inserts @c value into the \ref stringmap at @c key.
 *
 * @details Expands to `__sm_insert(map, key, SM_VAL(value))`, storing a copy of
 * the object pointed to by @c value. The copy's size is `sizeof(*value)`, so
 * @c value must point to a complete object type. An existing key is updated;
 * a larger value gets a new arena allocation. The stored value is the object
 * itself, and \ref sm_get() / \ref sm_foreach() expose a pointer to that
 * stored copy, not the pointer passed in.
 *
 * @code{.c}
 * arena_t *arena = arena_new(MiB(64), KiB(64));
 * stringmap_t *map = sm_new(arena, 0);
 *
 * string *key = string_from_cstr(arena, "language");
 * string *value = string_from_cstr(arena, "C");
 *
 * sm_insert(map, key, value);
 * string *got = sm_get(map, key);
 *
 * printf("%" print_string "\n", print_string_arg(got));
 * arena_free(arena);
 * @endcode
 *
 * @pre
 * - @c map, @c key, and @c value must be valid and cannot be `null`.
 * - @c key must not be empty.
 *
 * @param map The \ref stringmap to insert into.
 * @param key The key to insert.
 * @param value A pointer to the value object to copy.
 *
 * @return \ref CREATED for a new key, or \ref UPDATED for an existing one.
 *
 * @see \ref sm_get(), \ref sm_foreach(), \ref SM_VAL().
 */
#define sm_insert(map, key, value) __sm_insert(map, key, SM_VAL(value))

//
//
//

/**
 * @brief Removes the entry at @c key from the \ref stringmap.
 *
 * @details Marks the entry DEAD so probes continue past it, and frees the slot
 * for reuse.
 *
 * @pre
 * - @c map and @c key must be valid and cannot be `null`.
 * - @c key must not be empty.
 *
 * @param map The \ref stringmap to remove from.
 * @param key The key to remove.
 *
 * @return \ref KILLED when the key was found, or \ref NOT_FOUND when it was
 * not.
 */
stringmap_result_t sm_kill(stringmap_t *map, const string *key);

//
//
//

/**
 * @brief Gets the value at @c key from the \ref stringmap.
 *
 * @details Returns the stored value, or `null` when the key is absent or the
 * entry is dead.
 *
 * @pre
 * - @c map and @c key must be valid and cannot be `null`.
 * - @c key must not be empty.
 *
 * @param map The \ref stringmap to get from.
 * @param key The key to get.
 *
 * @return The value associated with @c key, or `null` when it is absent.
 */
void *sm_get(stringmap_t *map, const string *key);

//
//
//

/**
 * @brief Calls @c visit for every occupied entry.
 *
 * @details Walks the entry table in slot order, which is hash order, not
 * insertion order. The walk stops as soon as @c visit returns `false`.
 *
 * @note Do not insert into or kill entries of @c map from inside @c visit; a
 * grow reallocates the table and invalidates @c entry.
 *
 * @pre @c map and @c visit must be valid and cannot be `null`.
 *
 * @param map The \ref stringmap to walk.
 * @param visit The callback to call once per occupied entry.
 * @param userdata An opaque pointer handed to @c visit unchanged.
 */
void sm_foreach(stringmap_t *map, sm_visit_t visit, void *userdata);

#endif // !HTILS_STRINGMAP_H
