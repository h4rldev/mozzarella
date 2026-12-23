#ifndef MOZZARELLA_FILE_H
#define MOZZARELLA_FILE_H

/**
 * @file file.h
 * @brief File-backed image decoding.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Read a file and decode it as an image.
 *
 * @details Reads the file with explicit stdio error handling, decodes the
 * bytes with @ref mozzarella_decode, and frees its temporary file buffer before
 * returning.
 *
 * @pre @p out must be valid and cannot be null.
 *
 * @param arena The arena that owns the returned pixels.
 * @param path The file path.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on read, decoding, or unsupported-format
 * failure.
 */
b32 mozzarella_decode_file(arena_t *arena, const cstr *path,
                           mozzarella_image_t *out, string *err);

#endif // !MOZZARELLA_FILE_H
