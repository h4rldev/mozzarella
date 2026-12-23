#ifndef MOZZARELLA_CODECS_ICO_H
#define MOZZARELLA_CODECS_ICO_H

/**
 * @file codecs/ico.h
 * @brief ICO and CUR image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode an ICO or CUR image into RGBA8 pixels.
 *
 * @details Selects the largest directory entry and decodes its PNG or BMP
 * payload.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, unsupported, or
 * oversized input.
 */
b32 mozzarella_codec_ico_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

#endif // !MOZZARELLA_CODECS_ICO_H
