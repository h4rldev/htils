#ifdef HTILS_THREAD_SAFE

/***********************************/

#include <htils/basictypes.h>
#include <htils/thread.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <pthread.h>
#endif

/***********************************/

/**
 * @brief Runs a thread entry function.
 *
 * @details Adapts the portable entry signature to the platform's thread start
 * routine, reading the function and argument from the owner thread struct.
 *
 * @pre @c arg must point to a valid \ref htils_thread_t.
 *
 * @param arg The thread, as a `void *`.
 *
 * @return Always `null` on POSIX and `0` on Win32.
 */
#ifdef _WIN32
static DWORD WINAPI htils_thread_entry(LPVOID arg) {
  htils_thread_t *thread = (htils_thread_t *)arg;
  thread->fn(thread->arg);
  return 0;
}
#else
static void *htils_thread_entry(void *arg) {
  htils_thread_t *thread = (htils_thread_t *)arg;
  thread->fn(thread->arg);
  return null;
}
#endif

//
//
//

b32 htils_mutex_init(htils_mutex_t *mutex) {
#ifdef _WIN32
  InitializeSRWLock(&mutex->lock);
  return true;
#else
  return pthread_mutex_init(&mutex->native, null) == 0;
#endif
}

void htils_mutex_destroy(htils_mutex_t *mutex) {
#ifdef _WIN32
  (void)mutex;
#else
  pthread_mutex_destroy(&mutex->native);
#endif
}

void htils_mutex_lock(htils_mutex_t *mutex) {
#ifdef _WIN32
  AcquireSRWLockExclusive(&mutex->lock);
#else
  pthread_mutex_lock(&mutex->native);
#endif
}

void htils_mutex_unlock(htils_mutex_t *mutex) {
#ifdef _WIN32
  ReleaseSRWLockExclusive(&mutex->lock);
#else
  pthread_mutex_unlock(&mutex->native);
#endif
}

b32 htils_cond_init(htils_cond_t *cond) {
#ifdef _WIN32
  InitializeConditionVariable(&cond->native);
  return true;
#else
  return pthread_cond_init(&cond->native, null) == 0;
#endif
}

void htils_cond_destroy(htils_cond_t *cond) {
#ifdef _WIN32
  (void)cond;
#else
  pthread_cond_destroy(&cond->native);
#endif
}

void htils_cond_wait(htils_cond_t *cond, htils_mutex_t *mutex) {
#ifdef _WIN32
  SleepConditionVariableSRW(&cond->native, &mutex->lock, INFINITE, 0);
#else
  pthread_cond_wait(&cond->native, &mutex->native);
#endif
}

void htils_cond_signal(htils_cond_t *cond) {
#ifdef _WIN32
  WakeConditionVariable(&cond->native);
#else
  pthread_cond_signal(&cond->native);
#endif
}

void htils_cond_broadcast(htils_cond_t *cond) {
#ifdef _WIN32
  WakeAllConditionVariable(&cond->native);
#else
  pthread_cond_broadcast(&cond->native);
#endif
}

b32 htils_thread_start(htils_thread_t *thread, htils_thread_fn_t fn,
                       void *arg) {
  if (!thread || !fn)
    return false;

  thread->fn = fn;
  thread->arg = arg;

#ifdef _WIN32
  thread->handle = CreateThread(null, 0, htils_thread_entry, thread, 0, null);
  return thread->handle != null;
#else
  return pthread_create(&thread->handle, null, htils_thread_entry, thread) == 0;
#endif
}

void htils_thread_join(htils_thread_t *thread) {
#ifdef _WIN32
  if (!thread->handle)
    return;
  WaitForSingleObject(thread->handle, INFINITE);
  CloseHandle(thread->handle);
  thread->handle = null;
#else
  pthread_join(thread->handle, null);
#endif
}

void htils_thread_detach(htils_thread_t *thread) {
#ifdef _WIN32
  if (thread->handle) {
    CloseHandle(thread->handle);
    thread->handle = null;
  }
#else
  pthread_detach(thread->handle);
#endif
}

#else
int htils_thread_c_dummy(void) { return 0; }
#endif // !HTILS_THREAD_SAFE
