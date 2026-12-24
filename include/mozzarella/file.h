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

//
//
//

/**
 * @brief Read a file and decode one complete animation cycle.
 *
 * @details Reads the complete file with the same explicit stdio error handling
 * as @ref mozzarella_decode_file, invokes @ref mozzarella_decode_animation,
 * and releases the temporary file buffer before returning, including callback
 * abort and decode failure. On failure @p err receives a short static ASCII
 * message when non-null.
 *
 * @param path The file path.
 * @param batch_size Frames per callback batch, 1 to
 *   @ref MOZZARELLA_MAX_BATCH_FRAMES.
 * @param on_batch Batch callback, called at least once on success.
 * @param context Caller context passed to @p on_batch.
 * @param err Optional error string, or null.
 *
 * @return True when every frame was delivered, false on file read, invalid
 * input, unsupported format, abort, or callback failure.
 */
b32 mozzarella_decode_animation_file(const cstr *path, u32 batch_size,
                                     mozzarella_batch_fn on_batch,
                                     void *context, string *err);

#endif // !MOZZARELLA_FILE_H
