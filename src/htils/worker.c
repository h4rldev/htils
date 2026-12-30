#ifdef HTILS_THREAD_SAFE

/***********************************/

#include <stdatomic.h>
#include <stdio.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/thread.h>
#include <htils/worker.h>

/***********************************/

/**
 * @brief Runs a worker on its thread.
 *
 * @details Runs the sliced task in a loop across pause and stop checks, or the
 * single-shot function once, then clears the scratch arena.
 *
 * @pre @c arg must point to a valid \ref htils_worker_t.
 *
 * @param arg The worker to run, as a `void *`.
 */
static void htils_worker_entry(void *arg) {
  htils_worker_t *worker = (htils_worker_t *)arg;

  if (worker->task) {
    while (atomic_load(&worker->running)) {
      htils_mutex_lock(&worker->pause_mtx);
      while (atomic_load(&worker->pause) && atomic_load(&worker->running))
        htils_cond_wait(&worker->pause_cnd, &worker->pause_mtx);
      htils_mutex_unlock(&worker->pause_mtx);

      if (!atomic_load(&worker->running))
        break;

      htils_worker_step_t step =
          worker->task(worker->userdata, worker->scratch);
      if (step == HTILS_WORKER_DONE)
        break;
    }
  } else if (worker->fn)
    worker->fn(worker->userdata, worker->scratch);

  if (worker->scratch)
    arena_clear(worker->scratch);

  atomic_store(&worker->running, false);
}

//
//
//

/**
 * @brief Starts a worker thread.
 *
 * @details Takes the defaults for a `null` config, creates the scratch arena
 * and the pause primitives on first use, and spawns the thread.
 *
 * @param worker The worker to start.
 * @param config Worker options, or `null` for the defaults.
 *
 * @return True on success, or false when @c worker is `null`, already running,
 * or the thread or primitives could not be created.
 */
static b32 htils_worker_start(htils_worker_t *worker,
                              const htils_worker_config_t *config) {
  if (!worker) {
    fprintf(stderr, "[htils] worker is null\n");
    return false;
  }

  if (htils_worker_running(worker)) {
    fprintf(stderr, "[htils] worker is already running\n");
    return false;
  }

  htils_worker_config_t defaults = htils_worker_config_default();
  if (!config)
    config = &defaults;

  worker->detached = config->detach;
  worker->started = false;
  atomic_store(&worker->running, true);
  atomic_store(&worker->pause, false);

  if (!worker->scratch)
    worker->scratch = arena_new(GiB(1), MiB(1));

  if (!worker->primitives_init) {
    if (!htils_mutex_init(&worker->pause_mtx)) {
      fprintf(stderr, "[htils] failed to create worker mutex for worker %p\n",
              (void *)worker);
      atomic_store(&worker->running, false);
      return false;
    }

    if (!htils_cond_init(&worker->pause_cnd)) {
      fprintf(stderr,
              "[htils] failed to create worker condition for worker %p\n",
              (void *)worker);
      htils_mutex_destroy(&worker->pause_mtx);
      atomic_store(&worker->running, false);
      return false;
    }
    worker->primitives_init = true;
  }

  if (!htils_thread_start(&worker->thread, htils_worker_entry, worker)) {
    fprintf(stderr, "[htils] failed to create worker thread for worker %p\n",
            (void *)worker);
    atomic_store(&worker->running, false);
    return false;
  }

  worker->started = true;
  if (config->detach)
    htils_thread_detach(&worker->thread);

  return true;
}

//
//
//

htils_worker_config_t htils_worker_config_default(void) {
  return (htils_worker_config_t){0}; // 0 == false
}

b32 htils_worker_spawn(htils_worker_t *worker,
                       const htils_worker_config_t *config,
                       htils_worker_fn_t fn, void *userdata) {
  if (!worker || !fn) {
    fprintf(stderr, "[htils] worker or fn is null\n");
    return false;
  }

  worker->fn = fn;
  worker->task = null;
  worker->userdata = userdata;
  return htils_worker_start(worker, config);
}

b32 htils_worker_spawn_task(htils_worker_t *worker,
                            const htils_worker_config_t *config,
                            htils_worker_task_t task, void *userdata) {
  if (!worker || !task) {
    fprintf(stderr, "[htils] worker or task is null\n");
    return false;
  }

  worker->fn = null;
  worker->task = task;
  worker->userdata = userdata;
  return htils_worker_start(worker, config);
}

void htils_worker_request_stop(htils_worker_t *worker) {
  if (!worker)
    return;
  atomic_store(&worker->running, false);
  htils_mutex_lock(&worker->pause_mtx); // wake a paused worker so it can exit
  htils_cond_signal(&worker->pause_cnd);
  htils_mutex_unlock(&worker->pause_mtx);
}

void htils_worker_set_paused(htils_worker_t *worker, b32 paused) {
  if (!worker)
    return;
  atomic_store(&worker->pause, paused ? true : false);
  if (!paused) {
    htils_mutex_lock(&worker->pause_mtx);
    htils_cond_signal(&worker->pause_cnd);
    htils_mutex_unlock(&worker->pause_mtx);
  }
}

b32 htils_worker_running(const htils_worker_t *worker) {
  if (!worker)
    return false;

  return (b32)atomic_load(&worker->running);
}

b32 htils_worker_paused(const htils_worker_t *worker) {
  if (!worker)
    return false;

  return (b32)atomic_load(&worker->pause);
}

b32 htils_worker_should_stop(const htils_worker_t *worker) {
  if (!worker)
    return true;

  return !(b32)atomic_load(&worker->running);
}

void htils_worker_join(htils_worker_t *worker) {
  if (!worker || worker->detached || !worker->started)
    return;
  htils_thread_join(&worker->thread);
}

#else
int htils_worker_c_dummy(void) { return 0; }
#endif // !HTILS_THREAD_SAFE
