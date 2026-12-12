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
  dir_entry_t *entries = list_dir(arena, path);
  for (u64 i = 0; i < da_len(entries); i++) {
    if (!entries[i].is_dir && is_env_file(string_to_cstr(entries[i].name)))
      return path_join(arena, path, entries[i].name);

    if (entries[i].is_dir) {
      string *subdir_path = path_join(arena, path, entries[i].name);
      string *found = find_first_env_file(arena, subdir_path);
      if (found)
        return found;
    }
  }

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
