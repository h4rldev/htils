#ifndef HTILS_PATH_H
#define HTILS_PATH_H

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
 * after it into a new \ref string.
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the extension of.
 *
 * @return The extension of @c path including the dot, or `null` if it has
 * none.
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
 * @details Trims @c path to its stem: the basename without the final
 * extension, via pointer arithmetic, allocating the result with \ref
 * arena_alloc().
 *
 * @pre @c arena and @c path must be valid and cannot be `null`; @c path must
 * also be non-empty.
 *
 * @param arena The arena to allocate from.
 * @param path The path to get the stem of.
 *
 * @return The stem of the path, or `null` if it has no stem.
 */
string *path_stem(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Joins @c first and @c second.
 *
 * @details Inserts a separator between the paths when neither has one, and
 * collapses the separator when both have one.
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
 * @brief Makes a directory.
 *
 * @details Creates the directory at @c path with:
 *  - Linux: <a href="https://www.man7.org/linux/man-pages/man2/mkdir.2.html"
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
 *  - Linux: <a href="https://www.man7.org/linux/man-pages/man2/stat.2.html"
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
 *  - Linux: <a href="https://www.man7.org/linux/man-pages/man3/remove.3.html"
 * target="_blank">remove()</a>.
 *  - Windows: <a
 * href="https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shfileoperationw"
 * target="_blank">ShFileOperationW()</a>.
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
 * href="https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shfileoperationw"
 * target="_blank">ShFileOperationW()</a>.
 */
b32 path_remove(const string *path);

#endif // !HTILS_PATH_H
