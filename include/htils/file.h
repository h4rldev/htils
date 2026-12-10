#ifndef HTILS_FILE_H
#define HTILS_FILE_H

/***********************************/

#include <stdio.h>
#include <sys/stat.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/**
 * Safe macros for `fstat()` and `fileno()` that are compatible across
 * platforms.
 */
#if defined(_WIN32)
#include <windows.h>

#define fileno _fileno
#define stat _stat64
#define fstat _fstati64
#endif

/***********************************/

/**
 * @brief Gets the size of a file from a file stream.
 *
 * @details Reads the size with `fstat()`, after converting @c stream into a
 * file descriptor with `fileno()`, and returns the `st_size` field of the stat
 * structure.
 *
 * `fstat()` and `fileno()` are aliases:
 * - Linux: <a href="https://linux.die.net/man/2/fstat">fstat()</a> and
 * <a href="https://linux.die.net/man/3/fileno">fileno()</a>.
 * - Windows: <a
 * href="https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fstat-fstat32-fstat64-fstati64-fstat32i64-fstat64i32">_fstati64()</a>
 * and <a
 * href="https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fileno">_fileno()</a>.
 *
 * @pre @c stream must be valid and cannot be `null`.
 *
 * @param stream The file stream to get the size of.
 *
 * @return The size of the file in bytes.
 *
 * @see <a href="https://linux.die.net/man/2/fstat" target="_blank">fstat()</a>,
 * <a href="https://linux.die.net/man/3/fileno" target="_blank">fileno()</a>, <a
 * href="https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fstat-fstat32-fstat64-fstati64-fstat32i64-fstat64i32"
 * target="_blank">_fstati64()</a>, <a
 * href="https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fileno"
 * target="_blank">_fileno()</a>.
 */
u64 file_size_stream(FILE *stream);

//
//
//

/**
 * @brief Gets the size of a file at @c path.
 *
 * @details Opens the file and defers to \ref file_size_stream().
 *
 * @pre @c path must be valid and cannot be `null`.
 *
 * @param path The path to the file to get the size of.
 *
 * @return The size of the file in bytes.
 *
 * @see \ref file_size_stream()
 */
u64 file_size(const string *path);

//
//
//

/**
 * @brief Reads the contents of a file from @c stream into a \ref string.
 *
 * @details Reads @c stream to EOF with `fread()` and returns the bytes as a
 * \ref string, with the byte count in its @c len.
 *
 * @pre
 * - @c arena and @c stream must be valid and cannot be `null`.
 * - @c stream should be open with `"rb"`.
 *
 * @param arena The arena to allocate the contents from.
 * @param stream The file stream to read from.
 *
 * @return A \ref string containing the contents of the file, or `null` when
 * the stream has no bytes.
 *
 * @see <a href="https://en.cppreference.com/w/c/io/fread"
 * target="_blank">fread()</a>
 */
string *read_file_from_stream(arena_t *arena, FILE *stream);

//
//
//

/**
 * @brief Reads the contents of a file at @c path into a \ref string.
 *
 * @details Opens the file and defers to \ref read_file_from_stream().
 *
 * @pre @c arena and @c path must be valid and cannot be `null`.
 *
 * @param arena The arena to allocate the contents from.
 * @param path The path to the file to read.
 *
 * @return A \ref string containing the contents of the file, or `null` when the
 * file is empty.
 *
 * @see \ref read_file_from_stream()
 */
string *read_file(arena_t *arena, const string *path);

//
//
//

/**
 * @brief Reads @c bytes from @c stream into a \ref string.
 *
 * @details Allocates a block of @c bytes from @c arena and reads exactly
 * @c bytes into it with `fread()`; aborts when the read is incomplete.
 *
 * @pre
 * - @c arena and @c stream must be valid and cannot be `null`.
 * - @c stream should be open with `"rb"`.
 * - @c stream must contain at least @c bytes.
 * - @c bytes must be greater than 0.
 *
 * @param arena The arena to allocate the contents from.
 * @param stream The file stream to read from.
 * @param bytes The number of bytes to read.
 *
 * @return A \ref string containing exactly @c bytes.
 *
 * @see <a href="https://en.cppreference.com/w/c/io/fread"
 * target="_blank">fread()</a>
 */
string *read_file_from_stream_bytes(arena_t *arena, FILE *stream,
                                    const u64 bytes);

//
//
//

/**
 * @brief Reads @c bytes from the file at @c path into a \ref string.
 *
 * @details Opens the file and defers to \ref read_file_from_stream_bytes().
 *
 * @pre
 * - @c arena and @c path must be valid and cannot be `null`.
 * - The file must contain at least @c bytes.
 * - @c bytes must be greater than 0.
 *
 * @param arena The arena to allocate the contents from.
 * @param path The path to the file to read.
 * @param bytes The number of bytes to read.
 *
 * @return A \ref string containing exactly @c bytes.
 *
 * @see \ref read_file_from_stream_bytes()
 */
string *read_file_bytes(arena_t *arena, const string *path, const u64 bytes);

//
//
//

/**
 * @brief Writes @c contents to @c stream.
 *
 * @details Writes the @c len bytes of @c contents with `fwrite()`; aborts when
 * the write is incomplete.
 *
 * @pre
 * - @c stream and @c contents must be valid and cannot be `null`.
 * - @c contents must not be empty.
 * - @c stream should be open with `"wb"`.
 *
 * @param stream The file stream to write to.
 * @param contents The \ref string to write to the file.
 *
 * @return The number of bytes written.
 *
 * @see <a href="https://en.cppreference.com/w/c/io/fwrite"
 * target="_blank">fwrite()</a>
 */
u64 write_to_file_stream(FILE *stream, const string *contents);

//
//
//

/**
 * @brief Writes @c contents to the file at @c path.
 *
 * @details Opens the file and defers to \ref write_to_file_stream().
 *
 * @pre
 * - @c path and @c contents must be valid and cannot be `null`.
 * - @c contents must not be empty.
 *
 * @param path The path to the file to write to.
 * @param contents The \ref string to write to the file.
 *
 * @return The number of bytes written.
 *
 * @see \ref write_to_file_stream()
 */
u64 write_to_file(const string *path, const string *contents);

//
//
//

/**
 * @brief Writes @c bytes from @c contents to @c stream.
 *
 * @details Writes @c bytes from @c contents with `fwrite()`; aborts when the
 * write is incomplete.
 *
 * @pre
 * - @c stream and @c contents must be valid and cannot be `null`.
 * - @c contents must not be empty.
 * - @c contents must contain at least @c bytes.
 * - @c stream should be open with `"wb"`.
 * - @c bytes must be greater than 0.
 *
 * @param stream The file stream to write to.
 * @param contents The \ref string to write to the file.
 * @param bytes The number of bytes to write.
 *
 * @return The number of bytes written.
 *
 * @see <a href="https://en.cppreference.com/w/c/io/fwrite"
 * target="_blank">fwrite()</a>
 */
u64 write_to_file_stream_bytes(FILE *stream, const string *contents,
                               const u64 bytes);

//
//
//

/**
 * @brief Writes @c bytes from @c contents to the file at @c path.
 *
 * @details Opens the file and defers to \ref write_to_file_stream_bytes().
 *
 * @pre
 * - @c path and @c contents must be valid and cannot be `null`.
 * - @c contents must not be empty.
 * - @c contents must contain at least @c bytes.
 * - @c bytes must be greater than 0.
 *
 * @param path The path to the file to write to.
 * @param contents The \ref string to write to the file.
 * @param bytes The number of bytes to write.
 *
 * @return The number of bytes written.
 *
 * @see \ref write_to_file_stream_bytes()
 */
u64 write_to_file_bytes(const string *path, const string *contents,
                        const u64 bytes);

#endif // !HTILS_FILE_H
