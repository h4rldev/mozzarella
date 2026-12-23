#ifndef MOZZARELLA_DECODE_H
#define MOZZARELLA_DECODE_H

/**
 * @file decode.h
 * @brief Image decoding entry points.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode encoded image bytes into an RGBA8 image.
 *
 * @details The format is sniffed from the bytes. On failure @p out is zeroed
 * and @p err receives a short static ASCII message when non-null. The pixel
 * buffer is allocated from the caller's arena; temporary decode storage is
 * released before return.
 *
 * @pre @p out must be valid and cannot be null.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded image bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on unsupported, invalid, or truncated input.
 */
b32 mozzarella_decode(arena_t *arena, const u8 *bytes, u64 size,
                      mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Return the sniffed format name for some bytes.
 *
 * @details Uses the same sniff path as @ref mozzarella_decode. Returns one of
 * the static format names, such as `"png"`, `"jpeg"`, or `"tga"`, or null when
 * nothing matches.
 *
 * @param bytes The encoded image bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return The static format name, or null.
 */
const cstr *mozzarella_codec_name(const u8 *bytes, u64 size);

#endif // !MOZZARELLA_DECODE_H
