#ifndef HTILS_WORKER_H
#define HTILS_WORKER_H

/**
 * @file worker.h
 * @brief Worker tasks that run on their own threads.
 */

#ifndef HTILS_THREAD_SAFE
#error "htils workers are only available on thread-safe builds of htils"
#else

/***********************************/

#include <stdatomic.h>

#include <htils/arena.h>
#include <htils/atomic_types.h>
#include <htils/basictypes.h>
#include <htils/thread.h>

/***********************************/

/**
 * @brief Result of one task slice.
 */
typedef enum {
  HTILS_WORKER_CONTINUE, /**< Run another slice. */
  HTILS_WORKER_DONE,     /**< Finished; end the task. */
} htils_worker_step_t;

//
//
//

/**
 * @brief A single-shot worker body.
 *
 * @details Runs once on its own thread. @c userdata carries the task's inputs
 * and result: the caller pre-allocates the result storage and points a field
 * at it. @c scratch is private working memory, cleared when the task returns.
 * For a long task, poll \ref htils_worker_should_stop() and return early.
 *
 * @pre
 * - @c userdata must point to storage that is valid for reading and writing,
 *   unless the body is context-less.
 * - @c scratch must be valid and cannot be `null`.
 *
 * @param userdata The caller's task context (input and result).
 * @param scratch The worker's scratch \ref arena, cleared at task end.
 */
typedef void (*htils_worker_fn_t)(void *userdata, arena_t *scratch);

//
//
//

/**
 * @brief A sliced task body.
 *
 * @details Called repeatedly by a library-owned loop that checks stop and
 * pause between slices, so the body never polls. Do one bounded unit of work
 * per call and return. @c scratch persists across slices and is cleared only
 * when the task ends.
 *
 * @pre
 * - @c userdata must point to storage that is valid for reading and writing,
 *   unless the task is context-less.
 * - @c scratch must be valid and cannot be `null`.
 *
 * @param userdata The caller's task context (input and result).
 * @param scratch The worker's scratch \ref arena, kept between slices.
 *
 * @return \ref HTILS_WORKER_CONTINUE for another slice, or \ref
 * HTILS_WORKER_DONE to finish.
 */
typedef htils_worker_step_t (*htils_worker_task_t)(void *userdata,
                                                   arena_t *scratch);

//
//
//

/**
 * @brief Worker options.
 */
typedef struct htils_worker_config {
  b32 detach; /**< Fire-and-forget; skips join, poll running until false. */
} htils_worker_config_t;

//
//
//

/**
 * @brief A reusable worker slot.
 *
 * @details Caller-owned, one per concurrent task. Each slot owns one scratch
 * arena, created lazily on the first spawn, reused by later spawns, and cleared
 * at the end of every task. A slot must not be respawned while still running.
 * It runs either a single-shot @c fn or a sliced @c task (exactly one is set).
 *
 * @note The scratch arena is not freed by \ref htils_worker_join() or when a
 * task finishes. After a non-detached worker is joined, or a detached worker
 * has stopped running, release it with \ref arena_free() on @c scratch when the
 * slot is no longer needed.
 */
typedef struct htils_worker {
  htils_thread_t thread; /**< The worker thread. */
  arena_t *scratch;      /**< Private temp arena, cleared each task. */
  atomic_b32 running;    /**< Cleared when the task finishes or is stopped. */
  atomic_b32 pause;      /**< Pauses a sliced task between slices. */
  b32 detached;          /**< Whether the worker is fire-and-forget. */
  htils_worker_fn_t fn;  /**< The active single-shot body, or `null`. */
  htils_worker_task_t task; /**< The active sliced body, or `null`. */
  void *userdata;           /**< The active task context. */
  htils_mutex_t pause_mtx;  /**< Guards the pause wait. */
  htils_cond_t pause_cnd;   /**< Signalled on resume or stop. */
  b32 primitives_init; /**< Whether the mutex and condition were initialized. */
  b32 started; /**< Whether \ref thread was created and can be joined. */
} htils_worker_t;

//
//
//

/**
 * @brief Returns the default worker options.
 *
 * @details Returns a zero-initialized \ref htils_worker_config_t, so @c detach
 * is false and the worker is joinable with \ref htils_worker_join(). Passing
 * `null` as @c config to \ref htils_worker_spawn() or
 * \ref htils_worker_spawn_task() uses these defaults. Set @c detach to true
 * for a fire-and-forget worker, which is polled with
 * \ref htils_worker_running() instead of joined.
 *
 * @code{.c}
 * htils_worker_t worker = {0};
 * htils_worker_config_t cfg = htils_worker_config_default();
 *
 * htils_worker_spawn(&worker, &cfg, fn, userdata);
 * htils_worker_join(&worker);
 *
 * arena_free(worker.scratch);
 * @endcode
 *
 * @return A default \ref htils_worker_config_t with @c detach set to false.
 *
 * @see \ref htils_worker_spawn(), \ref htils_worker_spawn_task(),
 * \ref htils_worker_join().
 */
htils_worker_config_t htils_worker_config_default(void);

//
//
//

/**
 * @brief Spawns a single-shot worker.
 *
 * @details Runs @c fn once on a new thread. The slot must be zero-initialized
 * before its first spawn (for example `htils_worker_t worker = {0};`) and must
 * not already be running. Its scratch arena is created on first spawn, reused
 * by later spawns, and cleared at the end of every task.
 *
 * @pre
 * - @c worker must be valid and cannot be `null`; before its first spawn it
 *   must be zero-initialized, and it must not already be running.
 * - @c fn must be valid and cannot be `null`.
 *
 * @param worker The slot to initialize.
 * @param config Options, or `null` for the defaults.
 * @param fn The single-shot function to run.
 * @param userdata The task context passed to @c fn.
 *
 * @return True on success, or false when @c worker or @c fn is `null`, when
 * @c worker is already running, or when the thread or pause primitives could
 * not be created.
 */
b32 htils_worker_spawn(htils_worker_t *worker,
                       const htils_worker_config_t *config,
                       htils_worker_fn_t fn, void *userdata);

//
//
//

/**
 * @brief Spawns a sliced worker task.
 *
 * @details Runs @c task in a library-owned loop that checks stop and pause
 * between slices, so the body never polls. @c task returns \ref
 * HTILS_WORKER_CONTINUE to keep going, or \ref HTILS_WORKER_DONE to finish. The
 * slot must be zero-initialized before its first spawn (for example
 * `htils_worker_t worker = {0};`) and must not already be running. Its scratch
 * arena is created on first spawn, reused by later spawns, and cleared at the
 * end of every task.
 *
 * @pre
 * - @c worker must be valid and cannot be `null`; before its first spawn it
 *   must be zero-initialized, and it must not already be running.
 * - @c task must be valid and cannot be `null`.
 *
 * @param worker The slot to initialize.
 * @param config Options, or `null` for the defaults.
 * @param task The sliced task to run.
 * @param userdata The task context passed to @c task.
 *
 * @return True on success, or false when @c worker or @c task is `null`, when
 * @c worker is already running, or when the thread or pause primitives could
 * not be created.
 */
b32 htils_worker_spawn_task(htils_worker_t *worker,
                            const htils_worker_config_t *config,
                            htils_worker_task_t task, void *userdata);

//
//
//

/**
 * @brief Requests that a worker stop.
 *
 * @details Clears the running flag and signals the pause condition so a
 * paused sliced task wakes. A running sliced task returns from its current
 * slice and starts no new one; a single-shot body observes the request through
 * \ref htils_worker_should_stop(). Returns without waiting for the task to
 * finish, and is a no-op when @c worker is `null`.
 *
 * @pre @c worker, when not `null`, must have been initialized by a successful
 * \ref htils_worker_spawn() or \ref htils_worker_spawn_task() call.
 *
 * @param worker The worker to signal, or `null` to do nothing.
 */
void htils_worker_request_stop(htils_worker_t *worker);

//
//
//

/**
 * @brief Pauses or resumes a worker.
 *
 * @details Sets the worker's pause flag. A sliced task parks between slices
 * while the flag is set and resumes when it is cleared; clearing the flag also
 * signals the pause condition so a parked task wakes. A single-shot body is
 * not parked, but \ref htils_worker_paused() still reports the flag. Passing
 * `null` is a no-op.
 *
 * @pre @c worker, when not `null`, must have been initialized by a successful
 * \ref htils_worker_spawn() or \ref htils_worker_spawn_task() call.
 *
 * @param worker The worker to pause, or `null` to do nothing.
 * @param paused Whether to pause (true) or resume (false).
 */
void htils_worker_set_paused(htils_worker_t *worker, b32 paused);

//
//
//

/**
 * @brief Checks whether a worker is running a task.
 *
 * @param worker The worker to check.
 *
 * @return True if the worker is running a task; false when it is not, or when
 * @c worker is `null`.
 */
b32 htils_worker_running(const htils_worker_t *worker);

//
//
//

/**
 * @brief Checks whether a sliced worker is paused.
 *
 * @param worker The worker to check.
 *
 * @return True if the worker is paused; false when it is not, or when
 * @c worker is `null`.
 */
b32 htils_worker_paused(const htils_worker_t *worker);

//
//
//

/**
 * @brief Checks whether a stop was requested.
 *
 * @details Poll it from a single-shot body; a sliced body does not need to.
 *
 * @param worker The worker to check.
 *
 * @return True if a stop was requested, or when @c worker is `null`; false
 * otherwise.
 *
 * @see \ref htils_worker_request_stop()
 */
b32 htils_worker_should_stop(const htils_worker_t *worker);

//
//
//

/**
 * @brief Waits for the task to finish.
 *
 * @details Joins the thread. Call it exactly once for a non-detached worker; a
 * no-op when @c worker is `null`, detached, or was never started. Does not free
 * the scratch arena; release that separately with \ref arena_free().
 *
 * @param worker The worker to join.
 */
void htils_worker_join(htils_worker_t *worker);

#endif // !HTILS_THREAD_SAFE
#endif // !HTILS_WORKER_H
