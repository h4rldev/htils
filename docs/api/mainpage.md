# htils

htils

<span id="_index_1md_doxy__mainpage"></span>

A set of small utilities for C, primarily targeting Linux. This page is the API overview; each header under `include/htils` carries the full documentation, and the project README covers building.

## Arena allocator (htils/arena.h)

arena_t is a reserve-and-commit arena allocator. Allocate with arena_alloc or arena_alloc_zeroed, roll back to a saved position with arena_dealloc_to, and reclaim the whole arena with arena_clear; arena_free releases the backing memory.

temp_arena_t is a scoped child of an arena: it snapshots the parent on temp_arena_new and restores it on temp_arena_free.

## Strings (htils/string.h)

string is a growable byte string; string_slice is a non-owning view over one. Concatenate with string_concat, string_concatb and string_concatf, compare with stringcmp and stringcmpb, search with string_findc and string_find_sstr, split with string_split, and trim with string_trim / string_trim_left / string_trim_right.

## String builder (htils/string_builder.h)

string_builder_t is a string built out of parts. Append a string with sb_append, a C string with sb_append_cstr, or formatted output with sb_appendf; the buffer doubles as it fills, so a sequence of appends is linear in the final size. The result is a plain string at any point, read it as `builder->str`.

## Assert (htils/assert.h)

htils_assert reports the failed expression and exits, instead of aborting.

## String map (htils/stringmap.h)

stringmap_t is a string-keyed map. Insert with sm_insert and remove with sm_kill; operations return a stringmap_result_t.

## Paths (htils/path.h)

Filesystem path helpers: does_path_exist, make_dir and path_remove.

## Dynamic arrays (htils/darray.h)

Header-only, type-agnostic dynamic arrays. Create one with da_new, append with da_append, edit with da_insert and da_remove_at, search with da_find, and inspect or trim with da_len, da_cap, da_last, da_pop and da_clear.

## Sorting (htils/sort.h)

sort_unstable is an introsort: insertion sort on small ranges, a median-of-three or ninther pivot, and a heapsort fallback, with sorted and reversed input finishing in linear time. sort_stable is a powersort merge that keeps equal elements in order and takes an arena for its scratch space. Sort a dynamic array with da_sort or da_sort_stable; string_darray_sort and string_darray_sort_stable order an array of string pointers through stringcmpl.

## Math (htils/math.h)

`f32` vector and matrix math. vec2, vec3, vec4, quat, and a column-major mat4, where `mat4_mul(a, b)` applies `b` first. Vectors add, subtract, scale, and dot, with vec3_cross plus length and normalize per type; mat4_mul composes mat4_translate, mat4_scale, mat4_rotate, mat4_look_at, and the OpenGL clip-space mat4_perspective and mat4_ortho; the scalars are f32_clamp, f32_lerp, f32_radians and f32_degrees.

## File IO (htils/file.h)

Read a whole file with read_file (or read_file_bytes for a prefix) and write with write_to_file / write_to_file_bytes; the `*_stream` variants take a `FILE *`.

## CLI (htils/cli.h)

htils_cli_t is a small argument parser: register options with cli_add and parse with parse_cli.

## dotenv (htils/dotenv.h)

htils_dotenv_load parses a `.env` file.

## Threads (htils/thread.h)

Thread-safe builds only. A small platform layer over POSIX threads and Win32: htils_mutex_init and htils_mutex_destroy, htils_mutex_lock and htils_mutex_unlock; htils_cond_init and htils_cond_destroy, htils_cond_wait, htils_cond_signal and htils_cond_broadcast; and htils_thread_start, htils_thread_join and htils_thread_detach for a htils_thread_t.

## Workers (htils/worker.h)

Thread-safe builds only. htils_worker_t runs tasks off the main thread: configure with htils_worker_config_t (htils_worker_config_default), then htils_worker_spawn for a single-shot task or htils_worker_spawn_task for a sliced one. Tasks can poll htils_worker_should_stop and check htils_worker_paused.

## Tests (htils/test.h)

A tiny test framework: declare a test with HTILS_TEST, run it with HTILS_TEST_RUN, assert with HTILS_TEST_ASSERT, and finish with HTILS_TEST_RESULT.
