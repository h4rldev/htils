# htils

A set of small utilities for C, primarily targeting Linux. This page is the API
overview; each header under `include/htils` carries the full documentation, and
the project README covers building.

## Arena allocator (\ref htils/arena.h "htils/arena.h")

\ref arena_t is a reserve-and-commit arena allocator. Allocate with \ref
arena_alloc or \ref arena_alloc_zeroed, roll back to a saved position with \ref
arena_dealloc_to, and reclaim the whole arena with \ref arena_clear; \ref
arena_free releases the backing memory.

\ref temp_arena_t is a scoped child of an arena: it snapshots the parent on \ref
temp_arena_new and restores it on \ref temp_arena_free.

## Strings (\ref htils/string.h "htils/string.h")

\ref string is a growable byte string; \ref string_slice is a non-owning view
over one. Concatenate with \ref string_concat, \ref string_concatb and \ref
string_concatf, compare with \ref stringcmp and \ref stringcmpb, search with
\ref string_findc and \ref string_find_sstr, split with \ref string_split, and
trim with \ref string_trim / \ref string_trim_left / \ref string_trim_right.

## String builder (\ref htils/string_builder.h "htils/string_builder.h")

\ref string_builder_t is a string built out of parts. Append a \ref string with
\ref sb_append, a C string with \ref sb_append_cstr, or formatted output with
\ref sb_appendf; the buffer doubles as it fills, so a sequence of appends is
linear in the final size. The result is a plain \ref string at any point, read
it as `builder->str`.

## Assert (\ref htils/assert.h "htils/assert.h")

\ref htils_assert reports the failed expression and exits, instead of aborting.

## String map (\ref htils/stringmap.h "htils/stringmap.h")

\ref stringmap_t is a string-keyed map. Insert with \ref sm_insert and remove
with \ref sm_kill; operations return a \ref stringmap_result_t.

## Paths (\ref htils/path.h "htils/path.h")

Filesystem path helpers: \ref does_path_exist, \ref make_dir and \ref
path_remove.

## Dynamic arrays (\ref htils/darray.h "htils/darray.h")

Header-only, type-agnostic dynamic arrays. Create one with \ref da_new, append
with \ref da_append, edit with \ref da_insert and \ref da_remove_at, search with
\ref da_find, and inspect or trim with \ref da_len, \ref da_cap, \ref da_last,
\ref da_pop and \ref da_clear.

## Sorting (\ref htils/sort.h "htils/sort.h")

\ref sort_unstable is an introsort: insertion sort on small ranges, a
median-of-three or ninther pivot, and a heapsort fallback, with sorted and
reversed input finishing in linear time. \ref sort_stable is a powersort merge
that keeps equal elements in order and takes an \ref arena for its scratch
space. Sort a dynamic array with \ref da_sort or \ref da_sort_stable;
\ref string_darray_sort and \ref string_darray_sort_stable order an array of
\ref string pointers through \ref stringcmpl.

## Math (\ref htils/math.h "htils/math.h")

`f32` vector and matrix math. \ref vec2, \ref vec3, \ref vec4, \ref quat, and a
column-major \ref mat4, where `mat4_mul(a, b)` applies `b` first. Vectors add,
subtract, scale, and dot, with \ref vec3_cross plus length and normalize per
type; \ref mat4_mul composes \ref mat4_translate, \ref mat4_scale,
\ref mat4_rotate, \ref mat4_look_at, and the OpenGL clip-space
\ref mat4_perspective and \ref mat4_ortho; the scalars are \ref f32_clamp,
\ref f32_lerp, \ref f32_radians and \ref f32_degrees.

## File IO (\ref htils/file.h "htils/file.h")

Read a whole file with \ref read_file (or \ref read_file_bytes for a prefix) and
write with \ref write_to_file / \ref write_to_file_bytes; the `*_stream`
variants take a `FILE *`.

## CLI (\ref htils/cli.h "htils/cli.h")

\ref htils_cli_t is a small argument parser: register options with \ref cli_add
and parse with \ref parse_cli.

## dotenv (\ref htils/dotenv.h "htils/dotenv.h")

\ref htils_dotenv_load parses a `.env` file.

## Threads (\ref htils/thread.h "htils/thread.h")

Thread-safe builds only. A small platform layer over POSIX threads and Win32:
\ref htils_mutex_init and \ref htils_mutex_destroy, \ref htils_mutex_lock and
\ref htils_mutex_unlock; \ref htils_cond_init and \ref htils_cond_destroy,
\ref htils_cond_wait, \ref htils_cond_signal and \ref htils_cond_broadcast;
and \ref htils_thread_start, \ref htils_thread_join and
\ref htils_thread_detach for a \ref htils_thread_t.

## Workers (\ref htils/worker.h "htils/worker.h")

Thread-safe builds only. \ref htils_worker_t runs tasks off the main thread:
configure with \ref htils_worker_config_t (\ref htils_worker_config_default),
then \ref htils_worker_spawn for a single-shot task or \ref
htils_worker_spawn_task for a sliced one. Tasks can poll \ref
htils_worker_should_stop and check \ref htils_worker_paused.

## Tests (\ref htils/test.h "htils/test.h")

A tiny test framework: declare a test with \ref HTILS_TEST, run it with \ref
HTILS_TEST_RUN, assert with \ref HTILS_TEST_ASSERT, and finish with \ref
HTILS_TEST_RESULT.
