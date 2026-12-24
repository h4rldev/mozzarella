#ifndef MOZZARELLA_CODECS_AVIF_H
#define MOZZARELLA_CODECS_AVIF_H

/**
 * @file codecs/avif.h
 * @brief libavif AVIF image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode an AVIF still image into straight RGBA8 pixels.
 *
 * @details Decodes the primary AVIF image with libavif, converts it to
 * non-premultiplied RGBA8, and applies an embedded RGB ICC profile when
 * present. Animated AVIF sequences are not supported.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded AVIF bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_avif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe an AVIF header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_avif_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_AVIF_H
