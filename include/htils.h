#ifndef HTILS_H
#define HTILS_H

/**
 * @file htils.h
 * @brief Umbrella header that includes the whole library.
 */

/**
 * Disables types headers for current translation unit if NO_TYPES are defined.
 */
#ifndef NO_TYPES
#include <htils/basictypes.h>
#endif

#ifdef HTILS_USE_ALL
#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/cli.h>
#include <htils/darray.h>
#include <htils/dotenv.h>
#include <htils/file.h>
#include <htils/math.h>
#include <htils/path.h>
#include <htils/sort.h>
#include <htils/string.h>
#include <htils/string_builder.h>
#include <htils/stringmap.h>
#include <htils/test.h>
#include <htils/thread.h>
#include <htils/worker.h>
#endif

#ifdef HTILS_USE_MUSTHAVES
#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/darray.h>
#include <htils/string.h>
#endif

#ifdef HTILS_USE_ARENA
#include <htils/arena.h>
#endif

#ifdef HTILS_USE_ASSERT
#include <htils/assert.h>
#endif

#ifdef HTILS_USE_CLI
#include <htils/cli.h>
#endif

#ifdef HTILS_USE_SORT
#include <htils/sort.h>
#endif

#ifdef HTILS_USE_DARRAY
#include <htils/darray.h>
#endif

#ifdef HTILS_USE_DOTENV
#include <htils/dotenv.h>
#endif

#ifdef HTILS_USE_FILE
#include <htils/file.h>
#endif

#ifdef HTILS_USE_PATH
#include <htils/path.h>
#endif

#ifdef HTILS_USE_STRING
#include <htils/string.h>
#endif

#ifdef HTILS_USE_STRING_BUILDER
#include <htils/string_builder.h>
#endif

#ifdef HTILS_USE_STRINGMAP
#include <htils/stringmap.h>
#endif

#ifdef HTILS_USE_TEST
#include <htils/test.h>
#endif

#ifdef HTILS_USE_THREAD
#include <htils/thread.h>
#endif

#ifdef HTILS_USE_WORKER
#include <htils/worker.h>
#endif

#endif // !HTILS_H
