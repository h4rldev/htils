#ifndef HTILS_THREAD_H
#define HTILS_THREAD_H

/**
 * @file thread.h
 * @brief Small platform thread layer over POSIX threads and Win32.
 */

#ifndef HTILS_THREAD_SAFE
#error "htils threads are only available on thread-safe builds of htils"
#else

/***********************************/

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <pthread.h>
#endif

#include <htils/basictypes.h>

/***********************************/

/**
 * @brief A mutex.
 */
typedef struct htils_mutex {
#ifdef _WIN32
  SRWLOCK lock; /**< The underlying SRW lock. */
#else
  pthread_mutex_t native; /**< The underlying pthread mutex. */
#endif
} htils_mutex_t;

//
//
//

/**
 * @brief A condition variable.
 */
typedef struct htils_cond {
#ifdef _WIN32
  CONDITION_VARIABLE native; /**< The underlying condition variable. */
#else
  pthread_cond_t native; /**< The underlying pthread condition variable. */
#endif
} htils_cond_t;

//
//
//

/**
 * @brief A function run on a thread.
 *
 * @param arg The argument passed when the thread starts.
 */
typedef void (*htils_thread_fn_t)(void *arg);

//
//
//

/**
 * @brief A thread.
 *
 * @details The struct is caller-owned and must stay valid until the thread
 * finishes, because the thread entry wrapper reads @c fn and @c arg from it.
 */
typedef struct htils_thread {
#ifdef _WIN32
  HANDLE handle; /**< The underlying Win32 thread handle. */
#else
  pthread_t handle; /**< The underlying pthread handle. */
#endif
  htils_thread_fn_t fn; /**< The function to run on the thread. */
  void *arg;            /**< The argument passed to @c fn. */
} htils_thread_t;

//
//
//

/**
 * @brief Initializes a mutex.
 *
 * @details On POSIX this calls `pthread_mutex_init()`; on Win32 it calls
 * `InitializeSRWLock()`.
 *
 * @pre @c mutex must be valid and cannot be `null`.
 *
 * @param mutex The mutex to initialize.
 *
 * @return True on success, or false when the mutex could not be initialized.
 *
 * @see \ref htils_mutex_destroy()
 */
b32 htils_mutex_init(htils_mutex_t *mutex);

//
//
//

/**
 * @brief Destroys a mutex.
 *
 * @details On POSIX this calls `pthread_mutex_destroy()`; on Win32 there is
 * nothing to release because an SRW lock has no destructor.
 *
 * @pre @c mutex must be a valid, initialized mutex.
 *
 * @param mutex The mutex to destroy.
 *
 * @see \ref htils_mutex_init()
 */
void htils_mutex_destroy(htils_mutex_t *mutex);

//
//
//

/**
 * @brief Acquires a mutex.
 *
 * @details Blocks until the calling thread owns @c mutex.
 *
 * @pre @c mutex must be a valid, initialized mutex.
 *
 * @param mutex The mutex to lock.
 *
 * @see \ref htils_mutex_unlock()
 */
void htils_mutex_lock(htils_mutex_t *mutex);

//
//
//

/**
 * @brief Releases a mutex.
 *
 * @pre @c mutex must be locked by the calling thread.
 *
 * @param mutex The mutex to unlock.
 *
 * @see \ref htils_mutex_lock()
 */
void htils_mutex_unlock(htils_mutex_t *mutex);

//
//
//

/**
 * @brief Initializes a condition variable.
 *
 * @details On POSIX this calls `pthread_cond_init()`; on Win32 it calls
 * `InitializeConditionVariable()`.
 *
 * @pre @c cond must be valid and cannot be `null`.
 *
 * @param cond The condition variable to initialize.
 *
 * @return True on success, or false when the condition variable could not be
 * initialized.
 *
 * @see \ref htils_cond_destroy()
 */
b32 htils_cond_init(htils_cond_t *cond);

//
//
//

/**
 * @brief Destroys a condition variable.
 *
 * @details On POSIX this calls `pthread_cond_destroy()`; on Win32 there is
 * nothing to release.
 *
 * @pre @c cond must be a valid, initialized condition variable.
 *
 * @param cond The condition variable to destroy.
 *
 * @see \ref htils_cond_init()
 */
void htils_cond_destroy(htils_cond_t *cond);

//
//
//

/**
 * @brief Waits on a condition variable.
 *
 * @details Atomically releases @c mutex and blocks until @c cond is signalled
 * or broadcast, then reacquires @c mutex before returning.
 *
 * @pre
 * - @c cond must be a valid, initialized condition variable.
 * - @c mutex must be a valid, initialized mutex locked by the calling thread.
 *
 * @param cond The condition variable to wait on.
 * @param mutex The mutex guarding the condition.
 *
 * @see \ref htils_cond_signal(), \ref htils_cond_broadcast()
 */
void htils_cond_wait(htils_cond_t *cond, htils_mutex_t *mutex);

//
//
//

/**
 * @brief Wakes one thread waiting on a condition variable.
 *
 * @pre @c cond must be a valid, initialized condition variable.
 *
 * @param cond The condition variable to signal.
 *
 * @see \ref htils_cond_broadcast()
 */
void htils_cond_signal(htils_cond_t *cond);

//
//
//

/**
 * @brief Wakes all threads waiting on a condition variable.
 *
 * @pre @c cond must be a valid, initialized condition variable.
 *
 * @param cond The condition variable to broadcast.
 *
 * @see \ref htils_cond_signal()
 */
void htils_cond_broadcast(htils_cond_t *cond);

//
//
//

/**
 * @brief Starts a thread.
 *
 * @details Stores @c fn and @c arg in @c thread, then creates the platform
 * thread with a wrapper that runs `fn(arg)`. On POSIX this calls
 * `pthread_create()`; on Win32 it calls `CreateThread()`.
 *
 * @pre When not `null`, @c thread must point to a writable
 * \ref htils_thread_t and @c fn must be a valid function pointer.
 *
 * @param thread The caller-owned thread struct to initialize.
 * @param fn The function to run on the new thread.
 * @param arg The argument passed to @c fn.
 *
 * @return True on success, or false when @c thread or @c fn is `null`, or the
 * thread could not be created.
 *
 * @see \ref htils_thread_join(), \ref htils_thread_detach()
 */
b32 htils_thread_start(htils_thread_t *thread, htils_thread_fn_t fn, void *arg);

//
//
//

/**
 * @brief Waits for a thread to finish.
 *
 * @details On POSIX this calls `pthread_join()`; on Win32 it waits with
 * `WaitForSingleObject()` and closes the thread handle.
 *
 * @note Call it exactly once for a started, non-detached thread.
 *
 * @pre @c thread must be a valid, started thread that was not detached.
 *
 * @param thread The thread to join.
 *
 * @see \ref htils_thread_start()
 */
void htils_thread_join(htils_thread_t *thread);

//
//
//

/**
 * @brief Detaches a thread.
 *
 * @details Releases the thread handle without waiting, so the thread keeps
 * running until @c fn returns. On POSIX this calls `pthread_detach()`; on
 * Win32 it closes the thread handle.
 *
 * @pre @c thread must be a valid, started thread that was not joined.
 *
 * @param thread The thread to detach.
 *
 * @see \ref htils_thread_start()
 */
void htils_thread_detach(htils_thread_t *thread);

#endif // !HTILS_THREAD_SAFE
#endif // !HTILS_THREAD_H
