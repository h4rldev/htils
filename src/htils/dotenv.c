/***********************************/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/darray.h>
#include <htils/dotenv.h>
#include <htils/file.h>
#include <htils/path.h>
#include <htils/string.h>
#include <htils/string_builder.h>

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
#if defined(__linux__) || defined(__APPLE__)
  return setenv(key, value, 1) == 0;
#elif defined(_WIN32)
  return _putenv_s(key, value) == 0;
#else
  (void)key;
  (void)value;
  return false;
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
    str_slice.base[i] = (char)toupper(str_slice.base[i]);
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
 * @brief Checks whether a byte can start a variable name.
 *
 * @details Accepts ASCII letters and underscore.
 *
 * @param c The byte to check.
 *
 * @return True if @c c can start a variable name, false otherwise.
 */
static b32 is_var_start(u8 c) {
  return c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

//
//
//

/**
 * @brief Checks whether a byte can continue a variable name.
 *
 * @details Accepts ASCII letters, digits, and underscore.
 *
 * @param c The byte to check.
 *
 * @return True if @c c can continue a variable name, false otherwise.
 */
static b32 is_var_char(u8 c) {
  return is_var_start(c) || (c >= '0' && c <= '9');
}

//
//
//

/**
 * @brief Looks up an environment variable by name slice.
 *
 * @details Copies the name into the arena, NUL-terminates it, and calls
 * `getenv()`.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c base must be valid and cannot be `null`.
 *
 * @param arena The arena to allocate the temporary name from.
 * @param base The first byte of the variable name.
 * @param len The length of the variable name.
 *
 * @return The variable's value, or `null` when it is unset.
 */
static const cstr *dotenv_lookup(arena_t *arena, const u8 *base, u64 len) {
  if (len == 0)
    return null;

  cstr *name = arena_alloc(arena, cstr, len + 1);
  memcpy(name, base, len);
  name[len] = '\0';
  return getenv(name);
}

//
//
//

/**
 * @brief Appends one byte to a string builder.
 *
 * @details Wraps the byte in a temporary \ref string and delegates to
 * \ref sb_append().
 *
 * @pre @c builder must be valid and cannot be `null`.
 *
 * @param builder The builder to append to.
 * @param byte The byte to append.
 */
static void dotenv_append_byte(string_builder_t *builder, u8 byte) {
  string one = {.base = &byte, .len = 1};
  sb_append(builder, &one);
}

//
//
//

/**
 * @brief Expands variable references in a byte slice.
 *
 * @details Appends @c base to @c builder, replacing `$NAME` and `${NAME}`
 * with their environment values and supporting `${NAME:-default}` when the
 * variable is unset or empty. A backslash before `$` emits a literal `$`;
 * malformed references are emitted literally. Values read from the environment
 * are not expanded again.
 *
 * @pre
 * - @c arena and @c builder must be valid and cannot be `null`.
 * - @c base must be valid and cannot be `null`.
 *
 * @param arena The arena to allocate temporary names from.
 * @param builder The builder to append the result to.
 * @param base The first byte to expand.
 * @param len The number of bytes to expand.
 */
static void expand_slice(arena_t *arena, string_builder_t *builder,
                         const u8 *base, u64 len) {
  u64 i = 0;
  while (i < len) {
    u8 c = base[i];

    if (c == '\\' && i + 1 < len && base[i + 1] == '$') {
      dotenv_append_byte(builder, '$');
      i += 2;
      continue;
    }

    if (c != '$') {
      dotenv_append_byte(builder, c);
      i++;
      continue;
    }

    if (i + 1 >= len) {
      dotenv_append_byte(builder, '$');
      break;
    }

    u8 next = base[i + 1];
    if (next == '{') {
      u64 name_start = i + 2;
      u64 p = name_start;
      if (p < len && is_var_start(base[p])) {
        p++;
        while (p < len && is_var_char(base[p]))
          p++;

        u64 name_len = p - name_start;
        if (p < len && base[p] == '}') {
          const cstr *val = dotenv_lookup(arena, base + name_start, name_len);
          if (val && val[0] != '\0')
            sb_append_cstr(builder, val);
          i = p + 1;
          continue;
        }

        if (p + 1 < len && base[p] == ':' && base[p + 1] == '-') {
          u64 def_start = p + 2;
          u64 q = def_start;
          i32 depth = 1;
          while (q < len) {
            if (base[q] == '\\' && q + 1 < len && base[q + 1] == '$') {
              q += 2;
              continue;
            }
            if (q + 1 < len && base[q] == '$' && base[q + 1] == '{') {
              depth++;
              q += 2;
              continue;
            }
            if (base[q] == '}') {
              depth--;
              if (depth == 0)
                break;
            }
            q++;
          }

          if (q < len) {
            const cstr *val = dotenv_lookup(arena, base + name_start, name_len);
            if (val && val[0] != '\0')
              sb_append_cstr(builder, val);
            else
              expand_slice(arena, builder, base + def_start, q - def_start);
            i = q + 1;
            continue;
          }
        }
      }

      dotenv_append_byte(builder, '$');
      i++;
      continue;
    }

    if (is_var_start(next)) {
      u64 p = i + 1;
      while (p < len && is_var_char(base[p]))
        p++;

      const cstr *val = dotenv_lookup(arena, base + i + 1, p - (i + 1));
      if (val && val[0] != '\0')
        sb_append_cstr(builder, val);
      i = p;
      continue;
    }

    dotenv_append_byte(builder, '$');
    i++;
  }
}

//
//
//

/**
 * @brief Expands variable references in a value slice.
 *
 * @details Builds the expanded value with a \ref string_builder_t.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null` or empty.
 *
 * @param arena The arena to allocate the result from.
 * @param value The value slice to expand.
 *
 * @return The expanded string, or `null` when the result is empty.
 */
static string *expand_value(arena_t *arena, const string_slice *value) {
  string_builder_t *builder = sb_new(arena, value->len);
  expand_slice(arena, builder, value->base, value->len);
  if (builder->str->len == 0)
    return null;
  return builder->str;
}

//
//
//

/**
 * @brief Parses a line of a `.env` file.
 *
 * @details Skips empty lines, comments, and newlines; strips a lowercase
 * `export` prefix followed by whitespace; splits the line at the first '=';
 * trims and uppercases the key; trims quotes from the value; expands variable
 * references in the value unless it was single-quoted; and stores both in
 * @c arena. Sets @c value to `null` when the line has an empty value or
 * expands to one.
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

  u64 start = 0;
  if (line->len > 6 && memcmp(line->base, "export", 6) == 0 &&
      isspace((unsigned char)line->base[6]))
    start = 6;

  u8 *eq = memchr(line->base + start, '=', line->len - start);
  if (!eq)
    return false;
  u64 idx = (u64)(eq - line->base);

  string_slice key_slice = {.base = line->base + start, .len = idx - start};
  string_slice value_slice = {.base = line->base + idx + 1,
                              .len = line->len - idx - 1};

  if (key_slice.len > 0)
    string_trim(&key_slice);
  if (value_slice.len > 0)
    string_trim(&value_slice);

  if (key_slice.len == 0)
    return false;

  b32 literal = value_slice.len >= 2 && value_slice.base[0] == '\'' &&
                value_slice.base[value_slice.len - 1] == '\'';

  to_upper(key_slice);
  if (value_slice.len > 0)
    trim_quotes(&value_slice);

  string *key_string = string_new(arena, key_slice.len);
  memcpy(key_string->base, key_slice.base, key_slice.len);
  *key = key_string;

  if (value_slice.len == 0)
    *value = null;
  else if (literal) {
    string *value_string = string_new(arena, value_slice.len);
    memcpy(value_string->base, value_slice.base, value_slice.len);
    *value = value_string;
  } else
    *value = expand_value(arena, &value_slice);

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
