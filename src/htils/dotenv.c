/***********************************/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <htils/assert.h>
#include <htils/darray.h>
#include <htils/dotenv.h>
#include <htils/file.h>
#include <htils/path.h>
#include <htils/string.h>

#if defined(__linux__)
#include <dirent.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#error "Unsupported platform."
#endif

/***********************************/

/**
 * @brief A directory iterator over one directory's entries.
 *
 * @details Wraps the platform directory enumeration API, so the crawler does
 * not need platform-specific code at each call site.
 */
typedef struct dotenv_dir_t {
#if defined(__linux__)
  DIR *handle;          /**< The open directory stream. */
  struct dirent *entry; /**< The entry returned by the last read. */
#elif defined(_WIN32)
  HANDLE handle;         /**< The search handle. */
  WIN32_FIND_DATAA data; /**< The data of the last match. */
  b32 first;             /**< Whether the next match is the first one. */
#endif
} dotenv_dir_t;

/**
 * @brief Opens a directory for iteration.
 *
 * @details Calls `opendir()` on Linux, or `FindFirstFileA()` on Windows.
 *
 * @pre
 * - @c dir and @c path must be valid and cannot be `null`.
 * - @c arena must be valid and cannot be `null`.
 *
 * @note @c arena is only used on Windows, to build the search wildcard.
 *
 * @param dir The iterator to initialize.
 * @param arena The \ref arena to allocate from.
 * @param path The directory to open.
 *
 * @return True if the directory was opened, false otherwise.
 */
static b32 dotenv_dir_open(dotenv_dir_t *dir, arena_t *arena,
                           const string *path) {
#if defined(__linux__)
  (void)arena;
  dir->handle = opendir(string_to_cstr(path));
  return dir->handle != null;
#elif defined(_WIN32)
  string *wildcard = path_join(arena, path, HTILS_STR("*"));
  dir->handle = FindFirstFileA(string_to_cstr(wildcard), &dir->data);
  if (dir->handle == INVALID_HANDLE_VALUE)
    return false;

  dir->first = true;
  return true;
#endif
}

//
//
//

/**
 * @brief Advances the iterator to the next directory entry.
 *
 * @pre @c dir, @c name, and @c is_dir must be valid and cannot be `null`.
 *
 * @param dir The iterator to advance.
 * @param name Overwritten with the entry's name, valid until the next call.
 * @param is_dir Overwritten with whether the entry is a directory.
 *
 * @return True if an entry was read, false once the directory is exhausted.
 */
static b32 dotenv_dir_next(dotenv_dir_t *dir, const cstr **name, b32 *is_dir) {
#if defined(__linux__)
  dir->entry = readdir(dir->handle);
  if (!dir->entry)
    return false;

  *name = dir->entry->d_name;
  *is_dir = dir->entry->d_type == DT_DIR;
  return true;
#elif defined(_WIN32)
  if (!dir->first && !FindNextFileA(dir->handle, &dir->data))
    return false;

  dir->first = false;
  *name = dir->data.cFileName;
  *is_dir = (dir->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
  return true;
#endif
}

//
//
//

/**
 * @brief Closes a directory iterator.
 *
 * @pre @c dir must be valid and cannot be `null`.
 *
 * @param dir The iterator to close.
 */
static void dotenv_dir_close(dotenv_dir_t *dir) {
#if defined(__linux__)
  closedir(dir->handle);
#elif defined(_WIN32)
  FindClose(dir->handle);
#endif
}

//
//
//

/**
 * @brief Sets an environment variable, overwriting any existing value.
 *
 * @details Calls `setenv()` on Linux, or `_putenv_s()` on Windows.
 *
 * @pre @c key and @c value must be valid and cannot be `null`.
 *
 * @param key The environment variable name.
 * @param value The value to assign.
 *
 * @return True if the variable was set, false otherwise.
 */
static b32 dotenv_set_env(const cstr *key, const cstr *value) {
#if defined(__linux__)
  return setenv(key, value, 1) == 0;
#elif defined(_WIN32)
  return _putenv_s(key, value) == 0;
#endif
}

//
//
//

/**
 * @brief Checks whether a path is a `.env` file.
 *
 * @details Checks that the name ends with `.env`.
 *
 * @param path_name The path name to check.
 *
 * @return True if the path is a `.env` file, false otherwise.
 */
static b32 is_env_file(const cstr *path_name) {
  u64 len = strlen(path_name);
  if (len < 4)
    return false;

  return memcmp(path_name + len - 4, ".env", 4) == 0;
}

//
//
//

/**
 * @brief Finds the first `.env` file in a directory.
 *
 * @details Searches the directory, then each subdirectory depth first, and
 * returns the first `.env` file it finds.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`.
 *
 * @param arena The \ref arena to allocate from.
 * @param path The path to find the `.env` file in.
 *
 * @return The path to the `.env` file as a \ref string, or `null` when none
 * was found.
 */
static string *find_first_env_file(arena_t *arena, const string *path) {
  dotenv_dir_t dir;
  if (!dotenv_dir_open(&dir, arena, path))
    return null;

  const cstr *name;
  b32 is_dir;
  while (dotenv_dir_next(&dir, &name, &is_dir)) {
    if ((name[0] == '.' && name[1] == '\0') ||
        (name[0] == '.' && name[1] == '.' && name[2] == '\0'))
      continue;

    if (!is_dir && is_env_file(name)) {
      string *full_path = path_join(arena, path, HTILS_STR(name));
      dotenv_dir_close(&dir);
      return full_path;
    }

    if (is_dir) {
      string *subdir_path = path_join(arena, path, HTILS_STR(name));
      string *found = find_first_env_file(arena, subdir_path);
      if (found) {
        dotenv_dir_close(&dir);
        return found;
      }
    }
  }

  dotenv_dir_close(&dir);
  return null;
}

//
//
//

/**
 * @brief Converts a string to uppercase.
 *
 * @details Converts each character in place with `toupper()`.
 *
 * @pre @c str_slice must be valid and cannot be `null`.
 *
 * @param str_slice The string to convert.
 */
static void to_upper(string_slice str_slice) {
  for (u64 i = 0; i < str_slice.len; i++)
    str_slice.base[i] = toupper(str_slice.base[i]);
}

//
//
//

/**
 * @brief Trims matching quotes from a string.
 *
 * @details Removes one pair of matching double or single quotes by moving the
 * rest of the string left.
 *
 * @pre @c str must be valid and cannot be `null`; @c str must also be
 * non-empty.
 *
 * @param str The string to trim.
 */
static void trim_quotes(string_slice *str) {
  htils_assert(str != null && "String slice cannot be null.");
  htils_assert(str->len > 0 && "String slice cannot be empty.");
  htils_assert(str->base && "String slice base cannot be null.");

  if (str->len < 2)
    return;

  u8 first = str->base[0];
  u8 last = str->base[str->len - 1];

  if ((first == '"' && last == '"') || (first == '\'' && last == '\'')) {
    memmove(str->base, str->base + 1, str->len - 1);
    str->len -= 2;
  }
}

//
//
//

/**
 * @brief Parses a line of a `.env` file.
 *
 * @details Skips empty lines, comments, and newlines; splits the line at the
 * first '='; trims and uppercases the key; trims quotes from the value; and
 * stores both in @c arena. Sets @c value to `null` when the line has an empty
 * value.
 *
 * @pre
 * - @c arena and @c line must be valid and cannot be `null`.
 * - @c key and @c value must point to writable storage.
 *
 * @param arena The \ref arena to allocate from.
 * @param line The line to parse.
 * @param key Overwritten with the parsed key.
 * @param value Overwritten with the parsed value, or `null` when the line has
 * an empty value.
 *
 * @return True if the line was parsed, false otherwise.
 */
static b32 parse_line(arena_t *arena, string *line, string **key,
                      string **value) {
  if (!line)
    return false;

  if (line->len == 0)
    return false;

  if (line->base[0] == '#' || line->base[0] == ';')
    return false;

  if (line->base[0] == '\n' || line->base[0] == '\r')
    return false;

  i64 idx = string_findc(line, '=');
  if (idx < 0)
    return false;

  string_slice key_slice = {.base = line->base, .len = (u64)idx};
  string_slice value_slice = {.base = line->base + idx + 1,
                              .len = line->len - (u64)idx - 1};

  if (key_slice.len > 0)
    string_trim(&key_slice);
  if (value_slice.len > 0)
    string_trim(&value_slice);

  if (key_slice.len == 0)
    return false;

  to_upper(key_slice);
  if (value_slice.len > 0)
    trim_quotes(&value_slice);

  string *key_string = string_new(arena, key_slice.len);
  memcpy(key_string->base, key_slice.base, key_slice.len);
  *key = key_string;

  if (value_slice.len > 0) {
    string *value_string = string_new(arena, value_slice.len);
    memcpy(value_string->base, value_slice.base, value_slice.len);
    *value = value_string;
  } else
    *value = null;

  return true;
}

//
//
//

i32 htils_dotenv_load(arena_t *arena, const string *path) {
  htils_assert(path && "Path is null.");
  htils_assert(path->len > 0 && "Path is empty.");

  string *env_path;
  i32 matches = 0;

  if (!does_path_exist(path)) {
    fprintf(stderr, "Path does not exist: %s\n", string_to_cstr(path));
    return -1;
  }

  string *basename = path_basename(arena, path);
  if (basename && stringcmp(basename, HTILS_STR(".env")))
    env_path = (string *)path;
  else if (path_extension(arena, path) == null) {
    env_path = find_first_env_file(arena, path);
    if (!env_path)
      return 0;
  } else
    env_path = (string *)path; // Path doesn't have a .env or anything, but
                               // we'll read it anyways.

  string *contents = read_file(arena, env_path);
  if (!contents || contents->len == 0 || contents->base[0] == '\0')
    return 0;

  string **lines;
  da_new(arena, lines, 2);

  string_split(contents, '\n', &lines, arena);
  for (u64 i = 0; i < da_len(lines); i++) {
    string *line = lines[i];
    string *key = null;
    string *value = null;

    if (parse_line(arena, line, &key, &value) == false)
      continue;

    cstr *key_cstr = string_to_cstr(key);
    cstr *value_cstr = value ? string_to_cstr(value) : "";
    if (!dotenv_set_env(key_cstr, value_cstr)) {
      fprintf(stderr, "Failed to set env var: %s\n", string_to_cstr(key));
      return -1;
    }

    matches++;
  }

  return matches;
}
