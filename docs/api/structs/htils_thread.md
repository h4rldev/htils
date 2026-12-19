# htils_thread Struct Reference

htils_thread

A thread.

`#include <thread.h>`

## Data Fields

- pthread_t handle

- htils_thread_fn_t fn

- void \* arg

## Detailed Description

A thread.

The struct is caller-owned and must stay valid until the thread finishes, because the thread entry wrapper reads `fn` and `arg` from it.

## Field Documentation

### arg

arg

htils_thread

htils_thread

arg

`void* htils_thread::arg`

The argument passed to `fn`.

### fn

fn

htils_thread

htils_thread

fn

`htils_thread_fn_t htils_thread::fn`

The function to run on the thread.

### handle

handle

htils_thread

htils_thread

handle

`pthread_t htils_thread::handle`

The underlying pthread handle.

The documentation for this struct was generated from the following file:

include/htils/thread.h
