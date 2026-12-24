#ifndef MOZZARELLA_CODECS_TIFF_H
#define MOZZARELLA_CODECS_TIFF_H

/**
 * @file codecs/tiff.h
 * @brief libtiff baseline image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a TIFF image into straight RGBA8 pixels.
 *
 * @details Supports classic little- or big-endian TIFF strips with 1-, 2-,
 * 4-, or 8-bit grayscale, 8-bit palette, RGB, and RGBA samples. Tiled and
 * unsupported variants fail cleanly.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded TIFF bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_tiff_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a TIFF header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_tiff_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_TIFF_H
