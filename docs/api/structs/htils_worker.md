# htils_worker Struct Reference

A reusable worker slot.

`#include <worker.h>`

## Data Fields

- htils_thread_t thread

- arena_t \* scratch

- atomic_b32 running

- atomic_b32 pause

- b32 detached

- htils_worker_fn_t fn

- htils_worker_task_t task

- void \* userdata

- htils_mutex_t pause_mtx

- htils_cond_t pause_cnd

- b32 primitives_init

- b32 started

## Detailed Description

A reusable worker slot.

Caller-owned, one per concurrent task. Each slot owns one scratch arena, created lazily on the first spawn, reused by later spawns, and cleared at the end of every task. A slot must not be respawned while still running. It runs either a single-shot `fn` or a sliced `task` (exactly one is set).

> [!NOTE]
> The scratch arena is not freed by htils_worker_join() or when a task finishes. After a non-detached worker is joined, or a detached worker has stopped running, release it with arena_free() on `scratch` when the slot is no longer needed.

## Field Documentation

### detached

`b32 htils_worker::detached`

Whether the worker is fire-and-forget.

### fn

`htils_worker_fn_t htils_worker::fn`

The active single-shot body, or `null`.

### pause

`atomic_b32 htils_worker::pause`

Pauses a sliced task between slices.

### pause_cnd

`htils_cond_t htils_worker::pause_cnd`

Signalled on resume or stop.

### pause_mtx

`htils_mutex_t htils_worker::pause_mtx`

Guards the pause wait.

### primitives_init

`b32 htils_worker::primitives_init`

Whether the mutex and condition were initialized.

### running

`atomic_b32 htils_worker::running`

Cleared when the task finishes or is stopped.

### scratch

`arena_t* htils_worker::scratch`

Private temp arena, cleared each task.

### started

`b32 htils_worker::started`

Whether thread was created and can be joined.

### task

`htils_worker_task_t htils_worker::task`

The active sliced body, or `null`.

### thread

`htils_thread_t htils_worker::thread`

The worker thread.

### userdata

`void* htils_worker::userdata`

The active task context.

The documentation for this struct was generated from the following file:

include/htils/worker.h
