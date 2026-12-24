#ifndef MOZZARELLA_CODECS_SVG_H
#define MOZZARELLA_CODECS_SVG_H

/**
 * @file codecs/svg.h
 * @brief resvg-backed SVG decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a vector-only SVG image into RGBA8 pixels.
 *
 * @details Renders at the intrinsic viewport. Text, embedded raster images,
 * external resources, and CSS imports are rejected; scripts are ignored.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded SVG bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, unsupported, or oversized input.
 */
b32 mozzarella_codec_svg_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe an SVG header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_svg_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_SVG_H
