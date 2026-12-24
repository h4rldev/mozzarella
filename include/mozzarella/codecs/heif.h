#ifndef MOZZARELLA_CODECS_HEIF_H
#define MOZZARELLA_CODECS_HEIF_H

/**
 * @file codecs/heif.h
 * @brief libheif HEIF image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a HEIF still image into straight RGBA8 pixels.
 *
 * @details Decodes the primary HEIF image with libheif, converts it to
 * non-premultiplied RGBA8, and applies an embedded RGB ICC profile when
 * present. Animated or sequence HEIF images are not supported.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded HEIF bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_heif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a HEIF header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_heif_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_HEIF_H
