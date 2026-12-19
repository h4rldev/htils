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

  Pauses or resumes a sliced worker.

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

<div class="formalpara">

<div class="title">

Precondition

</div>

- `userdata` must point to storage that is valid for reading and writing, unless the body is context-less.

- `scratch` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                                  |
|----------|--------------------------------------------------|
| userdata | The caller's task context (input and result).    |
| scratch  | The worker's scratch arena, cleared at task end. |

</div>

### htils_worker_t

`typedef struct htils_worker htils_worker_t`

A reusable worker slot.

Caller-owned, one per concurrent task. Each slot owns one scratch arena, created lazily and cleared at the end of every task. A slot must not be respawned while still running. It runs either a single-shot `fn` or a sliced `task` (exactly one is set).

### htils_worker_task_t

`typedef htils_worker_step_t(* htils_worker_task_t) (void *userdata, arena_t *scratch)`

A sliced task body.

Called repeatedly by a library-owned loop that checks stop and pause between slices, so the body never polls. Do one bounded unit of work per call and return. `scratch` persists across slices and is cleared only when the task ends.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `userdata` must point to storage that is valid for reading and writing, unless the task is context-less.

- `scratch` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                                  |
|----------|--------------------------------------------------|
| userdata | The caller's task context (input and result).    |
| scratch  | The worker's scratch arena, kept between slices. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

HTILS_WORKER_CONTINUE for another slice, or HTILS_WORKER_DONE to finish.

</div>

## Enumeration Type Documentation

### htils_worker_step_t

`enum htils_worker_step_t`

Result of one task slice.

|                       |                         |
|-----------------------|-------------------------|
| HTILS_WORKER_CONTINUE | Run another slice.      |
| HTILS_WORKER_DONE     | Finished; end the task. |

Enumerator

## Function Documentation

### htils_worker_config_default()

`htils_worker_config_t htils_worker_config_default (void )`

Returns the default worker options.

Returns a zero-initialized htils_worker_config_t, so `detach` is false and the worker is joinable with htils_worker_join(). Passing `null` as `config` to htils_worker_spawn() or htils_worker_spawn_task() uses these defaults. Set `detach` to true for a fire-and-forget worker, which is polled with htils_worker_running() instead of joined.

``` c
htils_worker_config_t cfg = htils_worker_config_default();
htils_worker_spawn(&worker, &cfg, fn, userdata);
htils_worker_join(&worker);
```

<div class="formalpara">

<div class="title">

Returns

</div>

A default htils_worker_config_t with `detach` set to false.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_worker_spawn(), htils_worker_spawn_task(), htils_worker_join().

</div>

### htils_worker_join()

`void htils_worker_join (htils_worker_t * worker)`

Waits for the task to finish.

Joins the thread. Call it exactly once for a non-detached worker; a no-op when `worker` is `null`, detached, or was never started.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                     |
|--------|---------------------|
| worker | The worker to join. |

</div>

### htils_worker_paused()

`b32 htils_worker_paused (const htils_worker_t * worker)`

Checks whether a sliced worker is paused.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| worker | The worker to check. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the worker is paused; false when it is not, or when `worker` is `null`.

</div>

### htils_worker_request_stop()

`void htils_worker_request_stop (htils_worker_t * worker)`

Requests that a worker stop.

Clears the running flag. A sliced task stops at the next slice boundary; a single-shot body observes it through htils_worker_should_stop(). Non-blocking, and a no-op when `worker` is `null`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                       |
|--------|-----------------------|
| worker | The worker to signal. |

</div>

### htils_worker_running()

`b32 htils_worker_running (const htils_worker_t * worker)`

Checks whether a worker is running a task.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| worker | The worker to check. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if the worker is running a task; false when it is not, or when `worker` is `null`.

</div>

### htils_worker_set_paused()

`void htils_worker_set_paused (htils_worker_t * worker, b32 paused)`

Pauses or resumes a sliced worker.

Parks the worker between slices until it is resumed or stopped; a no-op for single-shot workers, for a slot that is not running, and when `worker` is `null`.

<div class="formalpara">

<div class="title">

Precondition

</div>

`worker` is a valid, running slot.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                            |
|--------|--------------------------------------------|
| worker | The worker to pause.                       |
| paused | Whether to pause (true) or resume (false). |

</div>

### htils_worker_should_stop()

`b32 htils_worker_should_stop (const htils_worker_t * worker)`

Checks whether a stop was requested.

Poll it from a single-shot body; a sliced body does not need to.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| worker | The worker to check. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True if a stop was requested, or when `worker` is `null`; false otherwise.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_worker_request_stop()

</div>

### htils_worker_spawn()

`b32 htils_worker_spawn (htils_worker_t * worker, const htils_worker_config_t * config, htils_worker_fn_t fn, void * userdata)`

Spawns a single-shot worker.

Runs `fn` once on a new thread; the slot must not already be running.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `worker` must be a valid slot that is not running.

- `fn` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                      |
|----------|--------------------------------------|
| worker   | The slot to initialize.              |
| config   | Options, or `null` for the defaults. |
| fn       | The single-shot function to run.     |
| userdata | The task context passed to `fn`.     |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True on success, or false when `worker` or `fn` is `null`, or the thread could not be created.

</div>

### htils_worker_spawn_task()

`b32 htils_worker_spawn_task (htils_worker_t * worker, const htils_worker_config_t * config, htils_worker_task_t task, void * userdata)`

Spawns a sliced worker task.

Runs `task` in a library-owned loop that checks stop and pause between slices, so the body never polls. `task` returns HTILS_WORKER_CONTINUE to keep going, or HTILS_WORKER_DONE to finish.

<div class="formalpara">

<div class="title">

Precondition

</div>

- `worker` must be a valid slot that is not running.

- `task` must be valid and cannot be `null`.

</div>

<div class="formalpara">

<div class="title">

Parameters

</div>

|          |                                      |
|----------|--------------------------------------|
| worker   | The slot to initialize.              |
| config   | Options, or `null` for the defaults. |
| task     | The sliced task to run.              |
| userdata | The task context passed to `task`.   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

True on success, or false when `worker` or `task` is `null`, or the thread could not be created.

</div>
