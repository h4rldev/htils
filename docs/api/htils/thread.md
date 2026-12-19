# include/htils/thread.h File Reference

include/htils/thread.h

Small platform thread layer over POSIX threads and Win32.

    #include <pthread.h>
    #include <htils/basictypes.h>

## Data Structures

- struct htils_mutex

  A mutex.

- struct htils_cond

  A condition variable.

- struct htils_thread

  A thread.

## Typedefs

- typedef struct htils_mutex htils_mutex_t

  A mutex.

- typedef struct htils_cond htils_cond_t

  A condition variable.

- typedef void(\* htils_thread_fn_t) (void \*arg)

  A function run on a thread.

- typedef struct htils_thread htils_thread_t

  A thread.

## Functions

- b32 htils_mutex_init (htils_mutex_t \*mutex)

  Initializes a mutex.

- void htils_mutex_destroy (htils_mutex_t \*mutex)

  Destroys a mutex.

- void htils_mutex_lock (htils_mutex_t \*mutex)

  Acquires a mutex.

- void htils_mutex_unlock (htils_mutex_t \*mutex)

  Releases a mutex.

- b32 htils_cond_init (htils_cond_t \*cond)

  Initializes a condition variable.

- void htils_cond_destroy (htils_cond_t \*cond)

  Destroys a condition variable.

- void htils_cond_wait (htils_cond_t \*cond, htils_mutex_t \*mutex)

  Waits on a condition variable.

- void htils_cond_signal (htils_cond_t \*cond)

  Wakes one thread waiting on a condition variable.

- void htils_cond_broadcast (htils_cond_t \*cond)

  Wakes all threads waiting on a condition variable.

- b32 htils_thread_start (htils_thread_t \*thread, htils_thread_fn_t fn, void \*arg)

  Starts a thread.

- void htils_thread_join (htils_thread_t \*thread)

  Waits for a thread to finish.

- void htils_thread_detach (htils_thread_t \*thread)

  Detaches a thread.

## Detailed Description

Small platform thread layer over POSIX threads and Win32.

## Typedef Documentation

### htils_cond_t

htils_cond_t

thread.h

thread.h

htils_cond_t

`typedef struct htils_cond htils_cond_t`

A condition variable.

### htils_mutex_t

htils_mutex_t

thread.h

thread.h

htils_mutex_t

`typedef struct htils_mutex htils_mutex_t`

A mutex.

### htils_thread_fn_t

htils_thread_fn_t

thread.h

thread.h

htils_thread_fn_t

`typedef void(* htils_thread_fn_t) (void *arg)`

A function run on a thread.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                                             |
|-----|---------------------------------------------|
| arg | The argument passed when the thread starts. |

</div>

### htils_thread_t

htils_thread_t

thread.h

thread.h

htils_thread_t

`typedef struct htils_thread htils_thread_t`

A thread.

The struct is caller-owned and must stay valid until the thread finishes, because the thread entry wrapper reads `fn` and `arg` from it.

## Function Documentation

### htils_cond_broadcast()

htils_cond_broadcast

thread.h

thread.h

htils_cond_broadcast

`void htils_cond_broadcast (htils_cond_t * cond)`

Wakes all threads waiting on a condition variable.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cond` must be a valid, initialized condition variable.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                      |
|------|--------------------------------------|
| cond | The condition variable to broadcast. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_cond_signal()

</div>

### htils_cond_destroy()

htils_cond_destroy

thread.h

thread.h

htils_cond_destroy

`void htils_cond_destroy (htils_cond_t * cond)`

Destroys a condition variable.

On POSIX this calls `pthread_cond_destroy()`; on Win32 there is nothing to release.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cond` must be a valid, initialized condition variable.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                    |
|------|------------------------------------|
| cond | The condition variable to destroy. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_cond_init()

</div>

### htils_cond_init()

htils_cond_init

thread.h

thread.h

htils_cond_init

`b32 htils_cond_init (htils_cond_t * cond)`

Initializes a condition variable.

On POSIX this calls `pthread_cond_init()`; on Win32 it calls `InitializeConditionVariable()`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cond` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                       |
|------|---------------------------------------|
| cond | The condition variable to initialize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True on success, or false when the condition variable could not be initialized.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_cond_destroy()

</div>

### htils_cond_signal()

htils_cond_signal

thread.h

thread.h

htils_cond_signal

`void htils_cond_signal (htils_cond_t * cond)`

Wakes one thread waiting on a condition variable.

<div class="formalpara">

<div class="title">

Precondition

</div>

`cond` must be a valid, initialized condition variable.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                                   |
|------|-----------------------------------|
| cond | The condition variable to signal. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_cond_broadcast()

</div>

### htils_cond_wait()

htils_cond_wait

thread.h

thread.h

htils_cond_wait

`void htils_cond_wait (htils_cond_t * cond, htils_mutex_t * mutex)`

Waits on a condition variable.

Atomically releases `mutex` and blocks until `cond` is signalled or broadcast, then reacquires `mutex` before returning.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `cond` must be a valid, initialized condition variable.

- `mutex` must be a valid, initialized mutex locked by the calling thread.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                                    |
|-------|------------------------------------|
| cond  | The condition variable to wait on. |
| mutex | The mutex guarding the condition.  |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_cond_signal(), htils_cond_broadcast()

</div>

### htils_mutex_destroy()

htils_mutex_destroy

thread.h

thread.h

htils_mutex_destroy

`void htils_mutex_destroy (htils_mutex_t * mutex)`

Destroys a mutex.

On POSIX this calls `pthread_mutex_destroy()`; on Win32 there is nothing to release because an SRW lock has no destructor.

<div class="formalpara">

<div class="title">

Precondition

</div>

`mutex` must be a valid, initialized mutex.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                       |
|-------|-----------------------|
| mutex | The mutex to destroy. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_mutex_init()

</div>

### htils_mutex_init()

htils_mutex_init

thread.h

thread.h

htils_mutex_init

`b32 htils_mutex_init (htils_mutex_t * mutex)`

Initializes a mutex.

On POSIX this calls `pthread_mutex_init()`; on Win32 it calls `InitializeSRWLock()`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`mutex` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                          |
|-------|--------------------------|
| mutex | The mutex to initialize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True on success, or false when the mutex could not be initialized.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_mutex_destroy()

</div>

### htils_mutex_lock()

htils_mutex_lock

thread.h

thread.h

htils_mutex_lock

`void htils_mutex_lock (htils_mutex_t * mutex)`

Acquires a mutex.

Blocks until the calling thread owns `mutex`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`mutex` must be a valid, initialized mutex.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                    |
|-------|--------------------|
| mutex | The mutex to lock. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_mutex_unlock()

</div>

### htils_mutex_unlock()

htils_mutex_unlock

thread.h

thread.h

htils_mutex_unlock

`void htils_mutex_unlock (htils_mutex_t * mutex)`

Releases a mutex.

<div class="formalpara">

<div class="title">

Precondition

</div>

`mutex` must be locked by the calling thread.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                      |
|-------|----------------------|
| mutex | The mutex to unlock. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_mutex_lock()

</div>

### htils_thread_detach()

htils_thread_detach

thread.h

thread.h

htils_thread_detach

`void htils_thread_detach (htils_thread_t * thread)`

Detaches a thread.

Releases the thread handle without waiting, so the thread keeps running until `fn` returns. On POSIX this calls `pthread_detach()`; on Win32 it closes the thread handle.

<div class="formalpara">

<div class="title">

Precondition

</div>

`thread` must be a valid, started thread that was not joined.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                       |
|--------|-----------------------|
| thread | The thread to detach. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_thread_start()

</div>

### htils_thread_join()

htils_thread_join

thread.h

thread.h

htils_thread_join

`void htils_thread_join (htils_thread_t * thread)`

Waits for a thread to finish.

On POSIX this calls `pthread_join()`; on Win32 it waits with `WaitForSingleObject()` and closes the thread handle.

> [!NOTE]
> Call it exactly once for a started, non-detached thread.

<div class="formalpara">

<div class="title">

Precondition

</div>

`thread` must be a valid, started thread that was not detached.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                     |
|--------|---------------------|
| thread | The thread to join. |

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_thread_start()

</div>

### htils_thread_start()

htils_thread_start

thread.h

thread.h

htils_thread_start

`b32 htils_thread_start (htils_thread_t * thread, htils_thread_fn_t fn, void * arg)`

Starts a thread.

Stores `fn` and `arg` in `thread`, then creates the platform thread with a wrapper that runs `fn(arg)`. On POSIX this calls `pthread_create()`; on Win32 it calls `CreateThread()`.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `thread` must be valid and cannot be `null`.

- `fn` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                               |
|--------|-----------------------------------------------|
| thread | The caller-owned thread struct to initialize. |
| fn     | The function to run on the new thread.        |
| arg    | The argument passed to `fn`.                  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True on success, or false when `thread` or `fn` is `null`, or the thread could not be created.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_thread_join(), htils_thread_detach()

</div>
