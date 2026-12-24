#ifndef MOZZARELLA_CODECS_JXL_H
#define MOZZARELLA_CODECS_JXL_H

/**
 * @file codecs/jxl.h
 * @brief libjxl JPEG XL image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a JPEG XL still image into straight RGBA8 pixels.
 *
 * @details Decodes the image with libjxl in codestream or container form,
 * converts it to non-premultiplied RGBA8 without applying orientation, and
 * applies the decoder output ICC profile when present. Animated JPEG XL
 * images are not supported.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded JPEG XL bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_jxl_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a JPEG XL header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_jxl_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_JXL_H
