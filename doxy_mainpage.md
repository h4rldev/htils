# htils

A set of small utilities for C, primarily targeting Linux. This page is the API
overview; each header under `include/htils` carries the full documentation, and
the project README covers building.

## Goals and scope

htils is a collection of small, dependency-free building blocks that a C program
can pull in one module at a time. Each header is self-contained and stays under
a few hundred lines, so the library is meant to be read as much as used: the
implementation of every helper fits on screen next to its documentation. The
selectors on \ref htils.h "htils.h" let a translation unit take only the modules
it needs, and no module pulls in another unless its API requires it.

Memory is handled by arena allocation rather than per-object ownership. An
\ref arena_t reserves address space up front and commits it in chunks, and it
frees in bulk: it does not track individual allocations, so \ref arena_dealloc
only rolls back the most recent one and \ref arena_dealloc_to returns to a saved
position. Long-lived memory is owned by an arena the caller creates and frees,
and short-lived memory is owned by a \ref temp_arena_t that restores its parent
when it goes out of scope. This keeps allocation linear and makes lifetimes
explicit, at the cost of caring about ownership only in terms of the arena a
value came from.

The library is not a framework and does not aim to be one. It has no build step
of its own for consumers, no global state beyond the program name used by
\ref htils_assert, and no error-handling policy to adopt: functions that can fail
report it through their return values, while programming errors terminate the
process through \ref htils_assert. It is also not a substitute for the C
standard library or for a general-purpose allocator; it covers the small,
repeated tasks that would otherwise be rewritten in every project.

## Including htils (\ref htils.h "htils.h")

Define selector macros before including `<htils.h>`. `HTILS_USE_ALL` includes
every public header, `HTILS_USE_MUSTHAVES` includes arena, assert, darray, and
string, and every other module has a `HTILS_USE_<MODULE>` selector, including
`HTILS_USE_MATH` and `HTILS_USE_ATOMIC_TYPES`. `HTILS_NO_TYPES` suppresses
`basictypes.h`. In a non-thread-safe build, `HTILS_USE_ALL` skips thread and
worker; defining `HTILS_USE_THREAD` or `HTILS_USE_WORKER` there is an error.

## Basic types (\ref htils/basictypes.h "htils/basictypes.h")

Fixed-width integer aliases (`u8`-`u64`, `i8`-`i64`), `f32` and `f64`, `b32`
with `true` and `false`, `cstr` and `ucstr`, `null`, `thread_local`, and
`HTILS_ALIGNMENT`.

## Atomic types (\ref htils/atomic_types.h "htils/atomic_types.h")

Header-only C11 atomic aliases `atomic_b32`, `atomic_u8`-`atomic_u64`,
`atomic_i8`-`atomic_i64`, `atomic_f32`, and `atomic_f64`, available through
`HTILS_USE_ATOMIC_TYPES` and `HTILS_USE_ALL` in any build.

## Arena allocator (\ref htils/arena.h "htils/arena.h")

\ref arena_t is a reserve-and-commit arena allocator; create one with
\ref arena_new. Allocate with \ref arena_alloc or \ref arena_alloc_zeroed, roll
back to a saved position with \ref arena_dealloc_to, deallocate the most recent
allocation with \ref arena_dealloc, and reclaim the whole arena with
\ref arena_clear; \ref arena_free releases the backing memory. Read usage with
\ref arena_get_stats and print it with \ref arena_print_stats.

\ref temp_arena_t is a scoped child of an arena: it snapshots the parent on
\ref temp_arena_new and restores it on \ref temp_arena_free.

## Strings (\ref htils/string.h "htils/string.h")

\ref string is a growable byte string; \ref string_slice is a non-owning view
over one. Create strings with \ref string_new and \ref string_from_cstr, copy
or convert with \ref string_dup, \ref string_dup_to_cstr, and
\ref string_to_cstr, and make views with \ref string_slice_from_cstr and
\ref string_slice_from_string. Concatenate with \ref string_concat,
\ref string_concatb, and \ref string_concatf, compare with \ref stringcmp,
\ref stringcmpb, and \ref stringcmpl, search with \ref string_findc and
\ref string_find_sstr, split with \ref string_split, replace with
\ref string_replace, and join with \ref string_join. Trim with
\ref string_trim, \ref string_trim_left, and \ref string_trim_right, change
case with \ref string_to_lower and \ref string_to_upper, and print with
\ref print_string and \ref print_string_arg.

## String builder (\ref htils/string_builder.h "htils/string_builder.h")

\ref string_builder_t is a string built out of parts; create one with
\ref sb_new. Append a \ref string with \ref sb_append, a C string with
\ref sb_append_cstr, or formatted output with \ref sb_appendf; the buffer
doubles as it fills, so a sequence of appends is linear in the final size. The
result is a plain \ref string at any point, read it as `builder->str`.

## Assert (\ref htils/assert.h "htils/assert.h")

\ref htils_assert reports the failed expression and exits, instead of aborting.
\ref htils_progname returns the program name used in the message.

## String map (\ref htils/stringmap.h "htils/stringmap.h")

\ref stringmap_t is a string-keyed map; create one with \ref sm_new. Insert
with \ref sm_insert, read with \ref sm_get, iterate with \ref sm_foreach, and
remove with \ref sm_kill. \ref sm_insert() and \ref sm_kill() return a
\ref stringmap_result_t; \ref sm_get() returns a pointer to the stored copy
(or `null` when the key is absent), and \ref sm_foreach() returns `void`.

## Paths (\ref htils/path.h "htils/path.h")

Filesystem path helpers. Split paths with \ref path_dirname,
\ref path_basename, \ref path_stem, and \ref path_extension; build and resolve
them with \ref path_join, \ref path_normalize, and \ref path_canonical. Check
existence with \ref does_path_exist, create directories with \ref make_dir,
remove with \ref path_remove, and list entries with \ref list_dir.

## Dynamic arrays (\ref htils/darray.h "htils/darray.h")

Header-only, type-agnostic dynamic arrays. Create one with \ref da_new, append
with \ref da_append, edit with \ref da_insert and \ref da_remove_at, search with
\ref da_find, and inspect or trim with \ref da_len, \ref da_cap, \ref da_last,
\ref da_pop, and \ref da_clear.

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
subtract, scale, and dot for every type, with \ref vec3_cross, plus length and
normalize; scalar helpers are \ref f32_clamp, \ref f32_lerp, \ref f32_radians,
\ref f32_degrees, \ref htils_min, and \ref htils_max. Quaternions use
\ref quat_identity, \ref quat_axis_angle, \ref quat_mul, \ref quat_normalize,
\ref quat_rotate_vec3, and \ref quat_to_mat4. \ref mat4_identity and
\ref mat4_transpose cover the basics, \ref mat4_mul composes
\ref mat4_translate, \ref mat4_scale, \ref mat4_rotate, \ref mat4_look_at,
\ref mat4_perspective, and \ref mat4_ortho, \ref mat4_inverse inverts a matrix,
and \ref mat4_mul_vec4 and \ref mat4_mul_point transform vectors and points.

## File IO (\ref htils/file.h "htils/file.h")

Read a whole file with \ref read_file (or \ref read_file_bytes for a prefix) and
write with \ref write_to_file or \ref write_to_file_bytes. Stream variants are
\ref read_file_from_stream, \ref read_file_from_stream_bytes,
\ref write_to_file_stream, and \ref write_to_file_stream_bytes. Get sizes with
\ref file_size and \ref file_size_stream.

## CLI (\ref htils/cli.h "htils/cli.h")

\ref htils_cli_t is a small argument parser. Create it with \ref cli_new,
register options with \ref cli_add, and parse with \ref parse_cli, which returns
the matched option, `'?'`, `':'`, `';'`, or `-1` at the end or after `--help`.

## dotenv (\ref htils/dotenv.h "htils/dotenv.h")

\ref htils_dotenv_load parses a `.env` file or a directory containing one and
returns the number of variables loaded, or `-1` on failure.

## JSON (\ref htils/json.h "htils/json.h")

Available through `HTILS_USE_JSON` and `HTILS_USE_ALL`. \ref json_parse decodes
a strict RFC 8259 document into an arena-owned \ref json_value_t tagged union
(null, bool, signed or unsigned integer, real, string, array, object) and fills
a \ref json_error_t with the byte offset and line/column on failure. Duplicate
object keys keep the first key's position and the last value; integers in the
64-bit signed or unsigned range stay exact, and other numbers become finite
`f64`. \ref json_parse_big and \ref json_parse_jsonc_big preserve integer
tokens outside the 64-bit ranges and reals outside the finite `f64` range as
\ref JSON_BIG exact tokens instead. Read object entries with
\ref json_object_get and array elements with \ref json_array_get, and append
compact JSON to a \ref string_builder_t with \ref json_write.
\ref json_parse_jsonc additionally accepts line and block comments and
single-quoted strings, attaches comments to values, and \ref json_write_jsonc
emits those comments back. Strict parsing and \ref json_write are unchanged.
\ref json_write_opts takes a nullable \ref json_write_options_t argument: `null` or
zero-initialized options keep compact output, and setting `pretty` enables
indentation (spaces with configurable width or tabs), LF or CRLF newlines,
optional `": "` spacing, and an optional trailing newline. Setting `jsonc`
emits attached comments in pretty mode as well.

## KDL (\ref htils/kdl.h "htils/kdl.h")

Available through `HTILS_USE_KDL` and `HTILS_USE_ALL`. \ref kdl_parser_init
creates a streaming pull parser for strict KDL v2 with \ref kdl_parser_next
emitting node, argument, property, and end events without building a tree.
\ref kdl_validate runs the same grammar and rewrite hook without events, and
\ref kdl_writer_init creates a strict KDL v2 writer into a
\ref string_builder_t with options for indentation, mandatory name quoting,
ASCII-only escaping, and a trailing newline. \ref kdl_parse_options_t carries
an optional whole-source \ref kdl_rewrite_fn hook so callers can normalize
dialects such as bare booleans before parsing or validation; strict KDL v2
remains the only built-in grammar. Type annotations, raw and multiline
strings, nested block comments, slashdash, and all KDL v2 number forms are
supported, with out-of-range numbers preserved as exact tokens and a default
nesting cap of 512. Decoded event strings come from a dedicated scratch arena
and remain valid only until the next parser call.

## XML (\ref htils/xml.h "htils/xml.h")

Available through `HTILS_USE_XML` and `HTILS_USE_ALL`. \ref xml_parse decodes a
strict XML 1.0 (5th edition) document into an arena-owned \ref xml_node_t tree
and fills a \ref xml_error_t with the input byte offset and line/column on
failure. Input may be UTF-8 or UTF-16 little or big endian, detected from a
byte order mark or an XML declaration; other encodings and XML 1.1 are rejected.
The XML declaration, comments, and processing instructions are validated and
discarded, and a `DOCTYPE` declaration including its internal subset is
validated and skipped without fetching external resources or building an entity
table. Only predefined entities and decimal or hexadecimal character references
are expanded, and unknown entities are rejected. Namespaces are kept as raw
qualified names, attributes are ordered and unique, and mixed content is kept
as ordered element and coalesced text children. Read attributes with
\ref xml_attr, the first matching child element with \ref xml_child, and text
node content with \ref xml_text.

## Threads (\ref htils/thread.h "htils/thread.h")

Thread-safe builds only. A small platform layer over POSIX threads and Win32:
\ref htils_mutex_init and \ref htils_mutex_destroy, \ref htils_mutex_lock and
\ref htils_mutex_unlock; \ref htils_cond_init and \ref htils_cond_destroy,
\ref htils_cond_wait, \ref htils_cond_signal, and \ref htils_cond_broadcast;
and \ref htils_thread_start, \ref htils_thread_join, and
\ref htils_thread_detach for a \ref htils_thread_t.

## Workers (\ref htils/worker.h "htils/worker.h")

Thread-safe builds only. \ref htils_worker_t runs tasks off the main thread:
configure with \ref htils_worker_config_t (\ref htils_worker_config_default),
then \ref htils_worker_spawn for a single-shot task or
\ref htils_worker_spawn_task for a sliced one. Control a running worker with
\ref htils_worker_request_stop, \ref htils_worker_set_paused,
\ref htils_worker_running, \ref htils_worker_paused, and
\ref htils_worker_should_stop, and wait for it with \ref htils_worker_join.

## Tests (\ref htils/test.h "htils/test.h")

A tiny test framework: declare a test with \ref HTILS_TEST, run it with \ref
HTILS_TEST_RUN, assert with \ref HTILS_TEST_ASSERT, \ref HTILS_TEST_ASSERT_EQ,
and \ref HTILS_TEST_ASSERT_EQ_MSG, return \ref HTILS_TEST_PASS or
\ref HTILS_TEST_SKIP, and finish with \ref HTILS_TEST_RESULT.
\ref htils_test_fail reports a failure directly.
