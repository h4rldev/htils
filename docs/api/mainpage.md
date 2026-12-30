# htils

A set of small utilities for C, primarily targeting Linux. This page is the API overview; each header under `include/htils` carries the full documentation, and the project README covers building.

## Goals and scope

htils is a collection of small, dependency-free building blocks that a C program can pull in one module at a time. Each header is self-contained and stays under a few hundred lines, so the library is meant to be read as much as used: the implementation of every helper fits on screen next to its documentation. The selectors on htils.h let a translation unit take only the modules it needs, and no module pulls in another unless its API requires it.

Memory is handled by arena allocation rather than per-object ownership. An arena_t reserves address space up front and commits it in chunks, and it frees in bulk: it does not track individual allocations, so arena_dealloc only rolls back the most recent one and arena_dealloc_to returns to a saved position. Long-lived memory is owned by an arena the caller creates and frees, and short-lived memory is owned by a temp_arena_t that restores its parent when it goes out of scope. This keeps allocation linear and makes lifetimes explicit, at the cost of caring about ownership only in terms of the arena a value came from.

The library is not a framework and does not aim to be one. It has no build step of its own for consumers, no global state beyond the program name used by htils_assert, and no error-handling policy to adopt: functions that can fail report it through their return values, while programming errors terminate the process through htils_assert. It is also not a substitute for the C standard library or for a general-purpose allocator; it covers the small, repeated tasks that would otherwise be rewritten in every project.

## Including htils (htils.h)

Define selector macros before including `<htils.h>`. `HTILS_USE_ALL` includes every public header, `HTILS_USE_MUSTHAVES` includes arena, assert, darray, and string, and every other module has a `HTILS_USE_<MODULE>` selector, including `HTILS_USE_MATH` and `HTILS_USE_ATOMIC_TYPES`. `HTILS_NO_TYPES` suppresses `basictypes.h`. In a non-thread-safe build, `HTILS_USE_ALL` skips thread and worker; defining `HTILS_USE_THREAD` or `HTILS_USE_WORKER` there is an error.

## Basic types (htils/basictypes.h)

Fixed-width integer aliases (`u8`-`u64`, `i8`-`i64`), `f32` and `f64`, `b32` with `true` and `false`, `cstr` and `ucstr`, `null`, `thread_local`, and `HTILS_ALIGNMENT`.

## Atomic types (htils/atomic_types.h)

Header-only C11 atomic aliases `atomic_b32`, `atomic_u8`-`atomic_u64`, `atomic_i8`-`atomic_i64`, `atomic_f32`, and `atomic_f64`, available through `HTILS_USE_ATOMIC_TYPES` and `HTILS_USE_ALL` in any build.

## Arena allocator (htils/arena.h)

arena_t is a reserve-and-commit arena allocator; create one with arena_new. Allocate with arena_alloc or arena_alloc_zeroed, roll back to a saved position with arena_dealloc_to, deallocate the most recent allocation with arena_dealloc, and reclaim the whole arena with arena_clear; arena_free releases the backing memory. Read usage with arena_get_stats and print it with arena_print_stats.

temp_arena_t is a scoped child of an arena: it snapshots the parent on temp_arena_new and restores it on temp_arena_free.

## Strings (htils/string.h)

string is a growable byte string; string_slice is a non-owning view over one. Create strings with string_new and string_from_cstr, copy or convert with string_dup, string_dup_to_cstr, and string_to_cstr, and make views with string_slice_from_cstr and string_slice_from_string. Concatenate with string_concat, string_concatb, and string_concatf, compare with stringcmp, stringcmpb, and stringcmpl, search with string_findc and string_find_sstr, split with string_split, replace with string_replace, and join with string_join. Trim with string_trim, string_trim_left, and string_trim_right, change case with string_to_lower and string_to_upper, and print with print_string and print_string_arg.

## String builder (htils/string_builder.h)

string_builder_t is a string built out of parts; create one with sb_new. Append a string with sb_append, a C string with sb_append_cstr, or formatted output with sb_appendf; the buffer doubles as it fills, so a sequence of appends is linear in the final size. The result is a plain string at any point, read it as `builder->str`.

## Assert (htils/assert.h)

htils_assert reports the failed expression and exits, instead of aborting. htils_progname returns the program name used in the message.

## String map (htils/stringmap.h)

stringmap_t is a string-keyed map; create one with sm_new. Insert with sm_insert, read with sm_get, iterate with sm_foreach, and remove with sm_kill. sm_insert() and sm_kill() return a stringmap_result_t; sm_get() returns a pointer to the stored copy (or `null` when the key is absent), and sm_foreach() returns `void`.

## Paths (htils/path.h)

Filesystem path helpers. Split paths with path_dirname, path_basename, path_stem, and path_extension; build and resolve them with path_join, path_normalize, and path_canonical. Check existence with does_path_exist, create directories with make_dir, remove with path_remove, and list entries with list_dir.

## Dynamic arrays (htils/darray.h)

Header-only, type-agnostic dynamic arrays. Create one with da_new, append with da_append, edit with da_insert and da_remove_at, search with da_find, and inspect or trim with da_len, da_cap, da_last, da_pop, and da_clear.

## Sorting (htils/sort.h)

sort_unstable is an introsort: insertion sort on small ranges, a median-of-three or ninther pivot, and a heapsort fallback, with sorted and reversed input finishing in linear time. sort_stable is a powersort merge that keeps equal elements in order and takes an arena for its scratch space. Sort a dynamic array with da_sort or da_sort_stable; string_darray_sort and string_darray_sort_stable order an array of string pointers through stringcmpl.

## Math (htils/math.h)

`f32` vector and matrix math. vec2, vec3, vec4, quat, and a column-major mat4, where `mat4_mul(a, b)` applies `b` first. Vectors add, subtract, scale, and dot for every type, with vec3_cross, plus length and normalize; scalar helpers are f32_clamp, f32_lerp, f32_radians, f32_degrees, htils_min, and htils_max. Quaternions use quat_identity, quat_axis_angle, quat_mul, quat_normalize, quat_rotate_vec3, and quat_to_mat4. mat4_identity and mat4_transpose cover the basics, mat4_mul composes mat4_translate, mat4_scale, mat4_rotate, mat4_look_at, mat4_perspective, and mat4_ortho, mat4_inverse inverts a matrix, and mat4_mul_vec4 and mat4_mul_point transform vectors and points.

## File IO (htils/file.h)

Read a whole file with read_file (or read_file_bytes for a prefix) and write with write_to_file or write_to_file_bytes. Stream variants are read_file_from_stream, read_file_from_stream_bytes, write_to_file_stream, and write_to_file_stream_bytes. Get sizes with file_size and file_size_stream.

## CLI (htils/cli.h)

htils_cli_t is a small argument parser. Create it with cli_new, register options with cli_add, and parse with parse_cli, which returns the matched option, `'?'`, `':'`, `';'`, or `-1` at the end or after `--help`.

## dotenv (htils/dotenv.h)

htils_dotenv_load parses a `.env` file or a directory containing one and returns the number of variables loaded, or `-1` on failure.

## JSON (htils/json.h)

Available through `HTILS_USE_JSON` and `HTILS_USE_ALL`. json_parse decodes a strict RFC 8259 document into an arena-owned json_value_t tagged union (null, bool, signed or unsigned integer, real, string, array, object) and fills a json_error_t with the byte offset and line/column on failure. Duplicate object keys keep the first key's position and the last value; integers in the 64-bit signed or unsigned range stay exact, and other numbers become finite `f64`. json_parse_big and json_parse_jsonc_big preserve integer tokens outside the 64-bit ranges and reals outside the finite `f64` range as JSON_BIG exact tokens instead. Read object entries with json_object_get and array elements with json_array_get, and append compact JSON to a string_builder_t with json_write. json_parse_jsonc additionally accepts line and block comments and single-quoted strings, attaches comments to values, and json_write_jsonc emits those comments back. Strict parsing and json_write are unchanged. json_write_opts takes a nullable json_write_options_t argument: `null` or zero-initialized options keep compact output, and setting `pretty` enables indentation (spaces with configurable width or tabs), LF or CRLF newlines, optional `": "` spacing, and an optional trailing newline. Setting `jsonc` emits attached comments in pretty mode as well.

## KDL (htils/kdl.h)

Available through `HTILS_USE_KDL` and `HTILS_USE_ALL`. kdl_parser_init creates a streaming pull parser for strict KDL v2 with kdl_parser_next emitting node, argument, property, and end events without building a tree. kdl_validate runs the same grammar and rewrite hook without events, and kdl_writer_init creates a strict KDL v2 writer into a string_builder_t with options for indentation, mandatory name quoting, ASCII-only escaping, and a trailing newline. kdl_parse_options_t carries an optional whole-source kdl_rewrite_fn hook so callers can normalize dialects such as bare booleans before parsing or validation; strict KDL v2 remains the only built-in grammar. Type annotations, raw and multiline strings, nested block comments, slashdash, and all KDL v2 number forms are supported, with out-of-range numbers preserved as exact tokens and a default nesting cap of 512. Decoded event strings come from a dedicated scratch arena and remain valid only until the next parser call.

## XML (htils/xml.h)

Available through `HTILS_USE_XML` and `HTILS_USE_ALL`. xml_parse decodes a strict XML 1.0 (5th edition) document into an arena-owned xml_node_t tree and fills a xml_error_t with the input byte offset and line/column on failure. Input may be UTF-8 or UTF-16 little or big endian, detected from a byte order mark or an XML declaration; other encodings and XML 1.1 are rejected. The XML declaration, comments, and processing instructions are validated and discarded, and a `DOCTYPE` declaration including its internal subset is validated and skipped without fetching external resources or building an entity table. Only predefined entities and decimal or hexadecimal character references are expanded, and unknown entities are rejected. Namespaces are kept as raw qualified names, attributes are ordered and unique, and mixed content is kept as ordered element and coalesced text children. Read attributes with xml_attr, the first matching child element with xml_child, and text node content with xml_text.

## Threads (htils/thread.h)

Thread-safe builds only. A small platform layer over POSIX threads and Win32: htils_mutex_init and htils_mutex_destroy, htils_mutex_lock and htils_mutex_unlock; htils_cond_init and htils_cond_destroy, htils_cond_wait, htils_cond_signal, and htils_cond_broadcast; and htils_thread_start, htils_thread_join, and htils_thread_detach for a htils_thread_t.

## Workers (htils/worker.h)

Thread-safe builds only. htils_worker_t runs tasks off the main thread: configure with htils_worker_config_t (htils_worker_config_default), then htils_worker_spawn for a single-shot task or htils_worker_spawn_task for a sliced one. Control a running worker with htils_worker_request_stop, htils_worker_set_paused, htils_worker_running, htils_worker_paused, and htils_worker_should_stop, and wait for it with htils_worker_join.

## Tests (htils/test.h)

A tiny test framework: declare a test with HTILS_TEST, run it with HTILS_TEST_RUN, assert with HTILS_TEST_ASSERT, HTILS_TEST_ASSERT_EQ, and HTILS_TEST_ASSERT_EQ_MSG, return HTILS_TEST_PASS or HTILS_TEST_SKIP, and finish with HTILS_TEST_RESULT. htils_test_fail reports a failure directly.
