#ifndef MOZZARELLA_CODECS_QOI_H
#define MOZZARELLA_CODECS_QOI_H

/**
 * @file codecs/qoi.h
 * @brief Quite OK Image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a QOI image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded QOI bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_qoi_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a QOI header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_qoi_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_QOI_H
