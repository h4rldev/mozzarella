#ifndef MOZZARELLA_CODECS_WEBP_H
#define MOZZARELLA_CODECS_WEBP_H

/**
 * @file codecs/webp.h
 * @brief libwebp image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a WebP image into RGBA8 pixels.
 *
 * @details Decodes only the first frame of an animated WebP.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded WebP bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_webp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err);

#endif // !MOZZARELLA_CODECS_WEBP_H
