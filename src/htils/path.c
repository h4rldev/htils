/***********************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/darray.h>
#include <htils/path.h>
#include <htils/string.h>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#else
#error "Unsupported platform."
#endif

/***********************************/

/**
 * @brief Checks whether a byte is a path separator.
 *
 * @param c The byte to test.
 *
 * @return True for '/' or '\\', false otherwise.
 */
static inline b32 is_sep(u8 c) { return c == '/' || c == '\\'; }

//
//
//

/** The separator a normalized path uses on this platform. */
#if defined(_WIN32)
static const u8 PATH_NATIVE_SEP = '\\';
#else
static const u8 PATH_NATIVE_SEP = '/';
#endif

//
//
//

/**
 * @brief Checks whether a directory entry name is `.` or `..`.
 *
 * @param name The entry name to test, a NUL-terminated C string.
 *
 * @return True for `.` or `..`, false otherwise.
 */
static b32 is_dot_entry(const cstr *name) {
  return (name[0] == '.' && name[1] == '\0') ||
         (name[0] == '.' && name[1] == '.' && name[2] == '\0');
}

//
//
//

string *path_canonical(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  const cstr *path_cstr = string_to_cstr(path);
#if defined(_WIN32)
  cstr *res = _fullpath(null, path_cstr, 0);
#elif defined(__linux__) || defined(__APPLE__)
  cstr *res = realpath(path_cstr, null);
#else
#error "Unsupported platform."
#endif
  if (!res)
    return null;

  string *out = string_from_cstr(arena, res);
  free(res);

  return out;
}

string *path_basename(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  u8 *end = path->base + path->len;
  while (end > path->base && is_sep(*(end - 1)))
    end--;

  u8 *start = end;
  while (start > path->base && !is_sep((*(start - 1))))
    start--;

  if (start == end)
    return null;

  string *out = string_new(arena, (u64)(end - start));
  memcpy(out->base, start, out->len);

  return out;
}

string *path_dirname(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  u8 *end = path->base + path->len;
  while (end > path->base && is_sep(*(end - 1)))
    end--;

  u8 *last_sep = end;
  while (last_sep > path->base && !is_sep(*(last_sep - 1)))
    last_sep--;

  if (last_sep > path->base) {
    u64 dir_len = (u64)(last_sep - 1 - path->base);

    if (dir_len == 0) {
      string *out = string_new(arena, 1);
      memcpy(out->base, path->base, 1);
      return out;
    }

    string *out = string_new(arena, dir_len);
    memcpy(out->base, path->base, dir_len);
    return out;
  }

  if (end > path->base)
    return string_from_cstr(arena, ".");

  string *out = string_new(arena, 1);
  memcpy(out->base, path->base, 1);

  return out;
}

string *path_extension(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  u8 *end = path->base + path->len;
  while (end > path->base && is_sep(*(end - 1)))
    end--;

  u8 *sep = end;
  while (sep > path->base && !is_sep(*(sep - 1)))
    sep--;

  u8 *dot = null;
  for (u8 *p = end - 1; p >= sep; p--) {
    if (*p == '.') {
      dot = p;
      break;
    }
  }

  if (dot && dot > sep && dot < end - 1) {
    u64 ext_len = (u64)(end - dot);
    string *ext = string_new(arena, ext_len);
    memcpy(ext->base, dot, ext_len);
    return ext;
  }

  return null;
}

string *path_stem(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  u8 *end = path->base + path->len;

  while (end > path->base && is_sep(*(end - 1)))
    end--;

  u8 *sep = end;
  while (sep > path->base && !is_sep(*(sep - 1)))
    sep--;

  u8 *dot = null;
  for (u8 *p = end - 1; p >= sep; p--)
    if (*p == '.') {
      if (p > sep)
        dot = p;
      break;
    }

  u64 stem_len = 0;
  if (dot)
    stem_len = (u64)(dot - sep);
  else
    stem_len = (u64)(end - sep);

  if (stem_len == 0)
    return null;

  string *stem = string_new(arena, stem_len);
  memcpy(stem->base, sep, stem_len);

  return stem;
}

string *path_join(arena_t *arena, const string *first, const string *second) {
  htils_assert(first != null && "First path cannot be null.");
  htils_assert(second != null && "Second path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(first->len > 0 && "First path cannot be empty.");
  htils_assert(first->base && "First path base cannot be null.");
  htils_assert(second->len > 0 && "Second path cannot be empty.");
  htils_assert(second->base && "Second path base cannot be null.");

  u8 first_ends_sep = (first->len > 0) && is_sep(first->base[first->len - 1]);
  u8 second_starts_sep = (second->len > 0) && is_sep(second->base[0]);

  u64 total_len = first->len + second->len;
  if (first_ends_sep && second_starts_sep)
    total_len--;
  else if (!first_ends_sep && !second_starts_sep && first->len > 0 &&
           second->len > 0)
    total_len++;

  string *out = string_new(arena, total_len);

  u8 *dst = out->base;
  memcpy(dst, first->base, first->len);
  dst += first->len;

  if (first_ends_sep && second_starts_sep)
    memcpy(dst, second->base + 1, second->len - 1);
  else if (!first_ends_sep && !second_starts_sep && first->len > 0 &&
           second->len > 0) {
    *dst++ = PATH_NATIVE_SEP;
    memcpy(dst, second->base, second->len);
  } else
    memcpy(dst, second->base, second->len);

  return out;
}

string *path_normalize(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  string *out = string_new(arena, path->len);
  u64 out_len = 0;
  u64 root_len = 0;
  u64 i = 0;

  if (path->len >= 2 && is_sep(path->base[0]) && is_sep(path->base[1])) {
    out->base[out_len++] = PATH_NATIVE_SEP;
    out->base[out_len++] = PATH_NATIVE_SEP;
    root_len = 2;
    i = 2;
  } else if (is_sep(path->base[0])) {
    out->base[out_len++] = PATH_NATIVE_SEP;
    root_len = 1;
    i = 1;
  } else if (path->len >= 2 && path->base[1] == ':') {
    out->base[out_len++] = path->base[0];
    out->base[out_len++] = ':';
    i = 2;
    root_len = 2;
    if (i < path->len && is_sep(path->base[i])) {
      out->base[out_len++] = PATH_NATIVE_SEP;
      i++;
      root_len = 3;
    }
  }

  while (i < path->len) {
    while (i < path->len && is_sep(path->base[i]))
      i++;

    u64 start = i;
    while (i < path->len && !is_sep(path->base[i]))
      i++;

    u64 comp_len = i - start;
    if (comp_len == 0)
      continue;

    if (comp_len == 1 && path->base[start] == '.')
      continue;

    if (comp_len == 2 && path->base[start] == '.' &&
        path->base[start + 1] == '.') {
      b32 last_is_dotdot =
          out_len >= root_len + 2 && out->base[out_len - 1] == '.' &&
          out->base[out_len - 2] == '.' &&
          (out_len == root_len + 2 || is_sep(out->base[out_len - 3]));

      if (out_len > root_len && !last_is_dotdot) {
        while (out_len > root_len && !is_sep(out->base[out_len - 1]))
          out_len--;
        if (out_len > root_len)
          out_len--;
      } else if (root_len == 0) {
        if (out_len > 0)
          out->base[out_len++] = PATH_NATIVE_SEP;
        out->base[out_len++] = '.';
        out->base[out_len++] = '.';
      }
      continue;
    }

    if (out_len > 0 && !is_sep(out->base[out_len - 1]) &&
        out->base[out_len - 1] != ':')
      out->base[out_len++] = PATH_NATIVE_SEP;
    memcpy(out->base + out_len, path->base + start, comp_len);
    out_len += comp_len;
  }

  if (out_len == 0) {
    out->base[0] = '.';
    out_len = 1;
  }

  out->len = out_len;
  return out;
}

dir_entry_t *list_dir(arena_t *arena, const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(arena != null && "Arena cannot be null.");

  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

  dir_entry_t *entries = null;

#if defined(_WIN32)
  string *wildcard = path_join(arena, path, HTILS_STR("*"));
  WIN32_FIND_DATAA data;
  HANDLE handle = FindFirstFileA(string_to_cstr(wildcard), &data);
  if (handle == INVALID_HANDLE_VALUE)
    return null;

  da_new(arena, entries, 16);
  do {
    if (is_dot_entry(data.cFileName))
      continue;

    dir_entry_t dir_entry = {
        .name = string_from_cstr(arena, data.cFileName),
        .is_dir = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 &&
                  (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0,
    };

    da_append(arena, entries, dir_entry);
  } while (FindNextFileA(handle, &data));

  b32 complete = GetLastError() == ERROR_NO_MORE_FILES;
  FindClose(handle);
  if (!complete)
    return null;
#elif defined(__linux__) || defined(__APPLE__)
  DIR *handle = opendir(string_to_cstr(path));
  if (!handle)
    return null;

  da_new(arena, entries, 16);
  struct dirent *entry;
  while ((entry = readdir(handle)) != null) {
    if (is_dot_entry(entry->d_name))
      continue;

    b32 is_dir = entry->d_type == DT_DIR;
    if (entry->d_type == DT_UNKNOWN) {
      struct stat st;
      if (fstatat(dirfd(handle), entry->d_name, &st, AT_SYMLINK_NOFOLLOW) == 0)
        is_dir = S_ISDIR(st.st_mode);
    }

    dir_entry_t dir_entry = {
        .name = string_from_cstr(arena, entry->d_name),
        .is_dir = is_dir,
    };

    da_append(arena, entries, dir_entry);
  }

  closedir(handle);
#else
#error "Unsupported platform."
#endif

  return entries;
}

b32 make_dir(const string *path) {
  htils_assert(path && "Path cannot be null.");
  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

#if defined(__linux__) || defined(__APPLE__)
  int res = mkdir(string_to_cstr(path), 0755);
  return res == 0;
#elif defined(_WIN32)
  int res = CreateDirectory(string_to_cstr(path), null);
  return res != 0;
#else
#error "Unsupported platform."
#endif
}

b32 does_path_exist(const string *path) {
  htils_assert(path && "Path cannot be null.");
  htils_assert(path->len > 0 && "Path cannot be empty.");
  htils_assert(path->base && "Path base cannot be null.");

#if defined(__linux__) || defined(__APPLE__)
  struct stat sb;
  return stat(string_to_cstr(path), &sb) == 0;
#elif defined(_WIN32)
  DWORD attrs = GetFileAttributes(string_to_cstr(path));
  return attrs != INVALID_FILE_ATTRIBUTES;
#else
#error "Unsupported platform."
#endif
}

b32 path_remove(const string *path) {
  htils_assert(path != null && "Path cannot be null.");
  htils_assert(path->len > 0 && "Path cannot be empty.");

#if defined(__linux__) || defined(__APPLE__)
  return remove(string_to_cstr(path)) == 0;
#elif defined(_WIN32)
  cstr *path_cstr = string_to_cstr(path);
  DWORD attrs = GetFileAttributesA(path_cstr);
  if (attrs == INVALID_FILE_ATTRIBUTES)
    return false;

  if (attrs & FILE_ATTRIBUTE_DIRECTORY)
    return RemoveDirectoryA(path_cstr) != 0;

  return DeleteFileA(path_cstr) != 0;
#else
#error "Unsupported platform."
#endif
}
