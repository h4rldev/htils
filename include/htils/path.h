#ifndef HTILS_PATH_H
#define HTILS_PATH_H

/**
 * @file path.h
 * @brief Path, directory, and file-system helpers.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief Gets the absolute/canonical path of @c path.
 *
 * @details Resolves @c path with <a
 * href="https://www.man7.org/linux/man-pages/man3/realpath.3.html"
 * target="_blank">realpath()</a>, or `_fullpath()` on Windows, and copies the
 * result into a new \ref string.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the absolute path of.
 *
 * @return The absolute path, or `null` if the path cannot be resolved.
 *
 * @see <a href="https://www.man7.org/linux/man-pages/man3/realpath.3.html"
 * target="_blank">realpath()</a>, \ref arena_alloc().
 */
string *path_canonical(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Gets the final component of @c path: the file name, or the last
 * directory.
 *
 * @details Trims trailing separators, finds the last component with pointer
 * arithmetic, and copies it into a new \ref string.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the basename of.
 *
 * @return The basename of the path, or `null` if it has no final component.
 */
string *path_basename(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Gets the dirname of @c path.
 *
 * @details Trims trailing separators and the last component, then copies what
 * remains into a new \ref string. Returns `"."` when @c path has no directory
 * part, and the separator itself for a path one level below a root.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the dirname of.
 *
 * @return The dirname of the path.
 *
 * @see \ref arena_alloc().
 */
string *path_dirname(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Gets the extension of @c path.
 *
 * @details Finds the last `.` in the final component and copies it and the text
 * after it into a new \ref string. A dot at the start or end of the component
 * does not count, so `.bashrc` and `foo.` have no extension.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the extension of.
 *
 * @return The extension of @c path including the dot, or `null` when the final
 * component has no dot or its last dot is the first or last byte.
 *
 * @see \ref arena_alloc().
 */
string *path_extension(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Gets the stem of @c path.
 *
 * @details Trims trailing separators, takes the final component, and removes
 * the last `.` and the text after it, allocating the result with \ref
 * arena_alloc(). A leading dot is kept, while a trailing dot is stripped:
 * `.bashrc` stays `.bashrc`, and `foo.` becomes `foo`.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the stem of.
 *
 * @return The stem of the path, or `null` when the final component is empty,
 * such as a root or a path made only of separators.
 */
string *path_stem(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Joins @c first and @c second.
 *
 * @details Inserts a separator between the paths when neither has one, and
 * collapses the separator when both have one. The inserted separator is the
 * platform's native one, `/` on Linux and macOS and `\` on Windows.
 *
 * @pre @c arena, @c first, and @c second must be valid and cannot be `null`;
 * @c first and @c second must also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param first The first path to join.
 * @param second The second path to join.
 *
 * @return The joined path.
 */
string *path_join(arena_t *arena, const string *first, const string *second);

//
//
//

/**
 * @brief Normalizes @c path lexically.
 *
 * @details Removes repeated separators and `.` components, folds `..` into the
 * previous component, keeps the root, and drops a trailing separator unless the
 * result is the root itself. The root is `/` or `//` for a POSIX path, `C:` or
 * `C:/` for a drive path, and a leading pair of separators (`\\` on Windows).
 * A UNC `\\server\share` prefix is not treated as a single root: `server` and
 * `share` are ordinary components, so `..` can fold them. A relative path
 * that folds to nothing becomes `"."`. Separators are written as the
 * platform's native one: `/` on Linux and macOS, `\` on Windows.
 *
 * The filesystem is never touched, so `..` is folded as text and symlinks are
 * not resolved; use \ref path_canonical() when the real target matters.
 *
 * @code{.c}
 * string *clean = path_normalize(arena,
 *     string_from_cstr(arena, "a/b/../c/./d/"));
 * // "a/c/d" on Linux and macOS
 * @endcode
 *
 * @note `"a/../.."` becomes `".."`, and `"/.."` becomes `"/"`.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to normalize.
 *
 * @return A new normalized path.
 *
 * @see \ref path_canonical(), \ref path_join().
 */
string *path_normalize(arena_t *arena, const string *path);

//
//
//

/**
 * @brief One entry returned by \ref list_dir().
 *
 * @details The name has no path prefix, and a separate flag carries the type,
 * so a caller does not have to check the filesystem again to tell files and
 * directories apart.
 */
typedef struct dir_entry {
  string *name; /**< The entry name, with no path prefix. */
  b32 is_dir; /**< True for real directories, not symlinks or reparse points. */
} dir_entry_t;

//
//
//

/**
 * @brief Lists the entries of the directory at @c path.
 *
 * @details Reads the directory with <a
 * href="https://www.man7.org/linux/man-pages/man3/readdir.3.html"
 * target="_blank">readdir()</a> on Linux and macOS, or <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-findfirstfilea"
 * target="_blank">FindFirstFileA()</a> on Windows, and appends one \ref
 * dir_entry_t per entry, skipping `.` and `..`. When `readdir()` reports
 * `DT_UNKNOWN`, the type is read with <a
 * href="https://www.man7.org/linux/man-pages/man2/stat.2.html"
 * target="_blank">fstatat()</a> instead. The order is the one the platform
 * returns; sort the result with \ref da_sort() when order matters.
 *
 * @note The array and every name are arena-owned; nothing is freed
 * individually.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty, and it must name a directory.
 *
 * @param arena The arena to allocate from.
 * @param path The directory to list.
 *
 * @return The entries as a darray, or `null` when the directory cannot be
 * opened. An empty directory returns an empty darray, so test with \ref
 * da_len() rather than against `null`.
 *
 * @see \ref path_join(), \ref path_normalize(), \ref da_len().
 */
dir_entry_t *list_dir(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Makes a directory.
 *
 * @details Creates the directory at @c path with:
 *  - Linux and macOS: <a
 * href="https://www.man7.org/linux/man-pages/man2/mkdir.2.html"
 * target="_blank">mkdir()</a>.
 *  - Windows: <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-createdirectory"
 * target="_blank">CreateDirectory()</a>.
 *
 * @pre @c path must be valid and cannot be `null`; it must also be non-empty.
 *
 * @param path The path to the directory to make.
 *
 * @return True if the directory was made, false if it failed.
 *
 * @see <a href="https://www.man7.org/linux/man-pages/man2/mkdir.2.html"
 * target="_blank">mkdir()</a>, <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-createdirectory"
 * target="_blank">CreateDirectory()</a>.
 */
b32 make_dir(const string *path);

//
//
//

/**
 * @brief Checks whether the path exists.
 *
 * @details Checks @c path with:
 *  - Linux and macOS: <a
 * href="https://www.man7.org/linux/man-pages/man2/stat.2.html"
 * target="_blank">stat()</a>.
 *  - Windows: <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileattributesa"
 * target="_blank">GetFileAttributes()</a>.
 *
 * @pre @c path must be valid and cannot be `null`; it must also be non-empty.
 *
 * @param path The path to check.
 *
 * @return True if the path exists, false if it doesn't.
 *
 * @see <a
 * href="https://www.man7.org/linux/man-pages/man2/stat.2.html"
 * target="_blank">stat()</a>, <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileattributesa"
 * target="_blank">GetFileAttributes()</a>.
 */
b32 does_path_exist(const string *path);

//
//
//

/**
 * @brief Removes a file or directory at @c path.
 *
 * @details Removes @c path with:
 *  - Linux and macOS: <a
 * href="https://www.man7.org/linux/man-pages/man3/remove.3.html"
 * target="_blank">remove()</a>.
 *  - Windows: <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-deletefilea"
 * target="_blank">DeleteFileA()</a> for a file, or <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-removedirectorya"
 * target="_blank">RemoveDirectoryA()</a> for a directory. Nothing goes to the
 * Recycle Bin, matching `remove()`.
 *
 * @note A directory must be empty, on every platform.
 *
 * @pre @c path must be valid and cannot be `null`; it must also be non-empty.
 *
 * @param path The path to remove.
 *
 * @return True if the path was removed, false if it failed.
 *
 * @see <a
 * href="https://www.man7.org/linux/man-pages/man2/remove.3.html"
 * target="_blank">remove()</a>, <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-deletefilea"
 * target="_blank">DeleteFileA()</a>.
 */
b32 path_remove(const string *path);

#endif // !HTILS_PATH_H
