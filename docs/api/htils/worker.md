# include/htils/worker.h File Reference

Worker tasks that run on their own threads.

    #include <stdatomic.h>
    #include <htils/arena.h>
    #include <htils/atomic_types.h>
    #include <htils/basictypes.h>
    #include <htils/thread.h>

## Data Structures

- struct htils_worker_config

  Worker options.

- struct htils_worker

  A reusable worker slot.

## Typedefs

- typedef void(\* htils_worker_fn_t) (void \*userdata, arena_t \*scratch)

  A single-shot worker body.

- typedef htils_worker_step_t(\* htils_worker_task_t) (void \*userdata, arena_t \*scratch)

  A sliced task body.

- typedef struct htils_worker_config htils_worker_config_t

  Worker options.

- typedef struct htils_worker htils_worker_t

  A reusable worker slot.

## Enumerations

- enum htils_worker_step_t { HTILS_WORKER_CONTINUE , HTILS_WORKER_DONE }

  Result of one task slice.

## Functions

- htils_worker_config_t htils_worker_config_default (void)

  Returns the default worker options.

- b32 htils_worker_spawn (htils_worker_t \*worker, const htils_worker_config_t \*config, htils_worker_fn_t fn, void \*userdata)

  Spawns a single-shot worker.

- b32 htils_worker_spawn_task (htils_worker_t \*worker, const htils_worker_config_t \*config, htils_worker_task_t task, void \*userdata)

  Spawns a sliced worker task.

- void htils_worker_request_stop (htils_worker_t \*worker)

  Requests that a worker stop.

- void htils_worker_set_paused (htils_worker_t \*worker, b32 paused)

  Pauses or resumes a worker.

- b32 htils_worker_running (const htils_worker_t \*worker)

  Checks whether a worker is running a task.

- b32 htils_worker_paused (const htils_worker_t \*worker)

  Checks whether a sliced worker is paused.

- b32 htils_worker_should_stop (const htils_worker_t \*worker)

  Checks whether a stop was requested.

- void htils_worker_join (htils_worker_t \*worker)

  Waits for the task to finish.

## Detailed Description

Worker tasks that run on their own threads.

## Typedef Documentation

### htils_worker_config_t

`typedef struct htils_worker_config htils_worker_config_t`

Worker options.

### htils_worker_fn_t

`typedef void(* htils_worker_fn_t) (void *userdata, arena_t *scratch)`

A single-shot worker body.

Runs once on its own thread. `userdata` carries the task's inputs and result: the caller pre-allocates the result storage and points a field at it. `scratch` is private working memory, cleared when the task returns. For a long task, poll htils_worker_should_stop() and return early.

**Precondition**

- `userdata` must point to storage that is valid for reading and writing, unless the body is context-less.

- `scratch` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| userdata | The caller's task context (input and result).    |
| scratch  | The worker's scratch arena, cleared at task end. |

### htils_worker_t

`typedef struct htils_worker htils_worker_t`

A reusable worker slot.

Caller-owned, one per concurrent task. Each slot owns one scratch arena, created lazily on the first spawn, reused by later spawns, and cleared at the end of every task. A slot must not be respawned while still running. It runs either a single-shot `fn` or a sliced `task` (exactly one is set).

> [!NOTE]
> The scratch arena is not freed by htils_worker_join() or when a task finishes. After a non-detached worker is joined, or a detached worker has stopped running, release it with arena_free() on `scratch` when the slot is no longer needed.

### htils_worker_task_t

`typedef htils_worker_step_t(* htils_worker_task_t) (void *userdata, arena_t *scratch)`

A sliced task body.

Called repeatedly by a library-owned loop that checks stop and pause between slices, so the body never polls. Do one bounded unit of work per call and return. `scratch` persists across slices and is cleared only when the task ends.

**Precondition**

- `userdata` must point to storage that is valid for reading and writing, unless the task is context-less.

- `scratch` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| userdata | The caller's task context (input and result).    |
| scratch  | The worker's scratch arena, kept between slices. |

**Returns**

HTILS_WORKER_CONTINUE for another slice, or HTILS_WORKER_DONE to finish.

## Enumeration Type Documentation

### htils_worker_step_t

`enum htils_worker_step_t`

Result of one task slice.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| HTILS_WORKER_CONTINUE | Run another slice.      |
| HTILS_WORKER_DONE     | Finished; end the task. |

## Function Documentation

### htils_worker_config_default()

`htils_worker_config_t htils_worker_config_default (void )`

Returns the default worker options.

Returns a zero-initialized htils_worker_config_t, so `detach` is false and the worker is joinable with htils_worker_join(). Passing `null` as `config` to htils_worker_spawn() or htils_worker_spawn_task() uses these defaults. Set `detach` to true for a fire-and-forget worker, which is polled with htils_worker_running() instead of joined.

``` c
htils_worker_t worker = {0};
htils_worker_config_t cfg = htils_worker_config_default();

htils_worker_spawn(&worker, &cfg, fn, userdata);
htils_worker_join(&worker);

arena_free(worker.scratch);
```

**Returns**

A default htils_worker_config_t with `detach` set to false.

**See also**

htils_worker_spawn(), htils_worker_spawn_task(), htils_worker_join().

### htils_worker_join()

`void htils_worker_join (htils_worker_t * worker)`

Waits for the task to finish.

Joins the thread. Call it exactly once for a non-detached worker; a no-op when `worker` is `null`, detached, or was never started. Does not free the scratch arena; release that separately with arena_free().

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to join. |

### htils_worker_paused()

`b32 htils_worker_paused (const htils_worker_t * worker)`

Checks whether a sliced worker is paused.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to check. |

**Returns**

True if the worker is paused; false when it is not, or when `worker` is `null`.

### htils_worker_request_stop()

`void htils_worker_request_stop (htils_worker_t * worker)`

Requests that a worker stop.

Clears the running flag and signals the pause condition so a paused sliced task wakes. A running sliced task returns from its current slice and starts no new one; a single-shot body observes the request through htils_worker_should_stop(). Returns without waiting for the task to finish, and is a no-op when `worker` is `null`.

**Precondition**

`worker`, when not `null`, must have been initialized by a successful htils_worker_spawn() or htils_worker_spawn_task() call.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to signal, or `null` to do nothing. |

### htils_worker_running()

`b32 htils_worker_running (const htils_worker_t * worker)`

Checks whether a worker is running a task.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to check. |

**Returns**

True if the worker is running a task; false when it is not, or when `worker` is `null`.

### htils_worker_set_paused()

`void htils_worker_set_paused (htils_worker_t * worker, b32 paused)`

Pauses or resumes a worker.

Sets the worker's pause flag. A sliced task parks between slices while the flag is set and resumes when it is cleared; clearing the flag also signals the pause condition so a parked task wakes. A single-shot body is not parked, but htils_worker_paused() still reports the flag. Passing `null` is a no-op.

**Precondition**

`worker`, when not `null`, must have been initialized by a successful htils_worker_spawn() or htils_worker_spawn_task() call.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to pause, or `null` to do nothing. |
| paused | Whether to pause (true) or resume (false).    |

### htils_worker_should_stop()

`b32 htils_worker_should_stop (const htils_worker_t * worker)`

Checks whether a stop was requested.

Poll it from a single-shot body; a sliced body does not need to.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker | The worker to check. |

**Returns**

True if a stop was requested, or when `worker` is `null`; false otherwise.

**See also**

htils_worker_request_stop()

### htils_worker_spawn()

`b32 htils_worker_spawn (htils_worker_t * worker, const htils_worker_config_t * config, htils_worker_fn_t fn, void * userdata)`

Spawns a single-shot worker.

Runs `fn` once on a new thread. The slot must be zero-initialized before its first spawn (for example `htils_worker_t worker = {0};`) and must not already be running. Its scratch arena is created on first spawn, reused by later spawns, and cleared at the end of every task.

**Precondition**

- `worker` must be valid and cannot be `null`; before its first spawn it must be zero-initialized, and it must not already be running.

- `fn` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker   | The slot to initialize.              |
| config   | Options, or `null` for the defaults. |
| fn       | The single-shot function to run.     |
| userdata | The task context passed to `fn`.     |

**Returns**

True on success, or false when `worker` or `fn` is `null`, when `worker` is already running, or when the thread or pause primitives could not be created.

### htils_worker_spawn_task()

`b32 htils_worker_spawn_task (htils_worker_t * worker, const htils_worker_config_t * config, htils_worker_task_t task, void * userdata)`

Spawns a sliced worker task.

Runs `task` in a library-owned loop that checks stop and pause between slices, so the body never polls. `task` returns HTILS_WORKER_CONTINUE to keep going, or HTILS_WORKER_DONE to finish. The slot must be zero-initialized before its first spawn (for example `htils_worker_t worker = {0};`) and must not already be running. Its scratch arena is created on first spawn, reused by later spawns, and cleared at the end of every task.

**Precondition**

- `worker` must be valid and cannot be `null`; before its first spawn it must be zero-initialized, and it must not already be running.

- `task` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| worker   | The slot to initialize.              |
| config   | Options, or `null` for the defaults. |
| task     | The sliced task to run.              |
| userdata | The task context passed to `task`.   |

**Returns**

True on success, or false when `worker` or `task` is `null`, when `worker` is already running, or when the thread or pause primitives could not be created.

