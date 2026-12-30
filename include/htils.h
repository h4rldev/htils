#ifndef HTILS_H
#define HTILS_H

/**
 * @file htils.h
 * @brief Umbrella header that includes the whole library.
 *
 * @details Define selector macros before including this header. `HTILS_USE_ALL`
 * includes every public header, `HTILS_USE_MUSTHAVES` includes arena, assert,
 * darray, and string, and each other module has a `HTILS_USE_<MODULE>`
 * selector. `HTILS_NO_TYPES` suppresses `basictypes.h`.
 *
 * @note With `HTILS_USE_ALL`, the thread and worker headers are included only
 * in a thread-safe build (`HTILS_THREAD_SAFE`). Defining `HTILS_USE_THREAD`
 * or `HTILS_USE_WORKER` directly in a non-thread-safe build is an error.
 */

/**
 * Disables types headers for current translation unit if `HTILS_NO_TYPES` is
 * defined.
 */
#ifndef HTILS_NO_TYPES
#include <htils/basictypes.h>
#endif // !HTILS_NO_TYPES

#ifdef HTILS_USE_ALL
#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/atomic_types.h>
#include <htils/cli.h>
#include <htils/darray.h>
#include <htils/dotenv.h>
#include <htils/file.h>
#include <htils/json.h>
#include <htils/kdl.h>
#include <htils/math.h>
#include <htils/path.h>
#include <htils/sort.h>
#include <htils/string.h>
#include <htils/string_builder.h>
#include <htils/stringmap.h>
#include <htils/test.h>

#ifdef HTILS_THREAD_SAFE
#include <htils/thread.h>
#include <htils/worker.h>
#endif // !HTILS_THREAD_SAFE

#include <htils/xml.h>

#endif // !HTILS_USE_ALL

#ifdef HTILS_USE_MUSTHAVES
#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/darray.h>
#include <htils/string.h>
#endif // !HTILS_USE_MUSTHAVES

#ifdef HTILS_USE_ARENA
#include <htils/arena.h>
#endif // !HTILS_USE_ARENA

#ifdef HTILS_USE_ASSERT
#include <htils/assert.h>
#endif // !HTILS_USE_ASSERT

#ifdef HTILS_USE_ATOMIC_TYPES
#include <htils/atomic_types.h>
#endif // !HTILS_USE_ATOMIC_TYPES

#ifdef HTILS_USE_CLI
#include <htils/cli.h>
#endif // !HTILS_USE_CLI

#ifdef HTILS_USE_SORT
#include <htils/sort.h>
#endif // !HTILS_USE_SORT

#ifdef HTILS_USE_DARRAY
#include <htils/darray.h>
#endif // !HTILS_USE_DARRAY

#ifdef HTILS_USE_DOTENV
#include <htils/dotenv.h>
#endif // !HTILS_USE_DOTENV

#ifdef HTILS_USE_FILE
#include <htils/file.h>
#endif // !HTILS_USE_FILE

#ifdef HTILS_USE_JSON
#include <htils/json.h>
#endif // !HTILS_USE_JSON

#ifdef HTILS_USE_KDL
#include <htils/kdl.h>
#endif // !HTILS_USE_KDL

#ifdef HTILS_USE_MATH
#include <htils/math.h>
#endif // !HTILS_USE_MATH

#ifdef HTILS_USE_PATH
#include <htils/path.h>
#endif // !HTILS_USE_PATH

#ifdef HTILS_USE_STRING
#include <htils/string.h>
#endif // !HTILS_USE_STRING

#ifdef HTILS_USE_STRING_BUILDER
#include <htils/string_builder.h>
#endif // !HTILS_USE_STRING_BUILDER

#ifdef HTILS_USE_STRINGMAP
#include <htils/stringmap.h>
#endif // !HTILS_USE_STRINGMAP

#ifdef HTILS_USE_TEST
#include <htils/test.h>
#endif // !HTILS_USE_TEST

#ifdef HTILS_USE_THREAD
#include <htils/thread.h>
#endif // !HTILS_USE_THREAD

#ifdef HTILS_USE_WORKER
#include <htils/worker.h>
#endif // !HTILS_USE_WORKER

#ifdef HTILS_USE_XML
#include <htils/xml.h>
#endif // !HTILS_USE_XML

#endif // !HTILS_H
