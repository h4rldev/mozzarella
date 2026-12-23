#ifndef MOZZARELLA_CODECS_WUFFS_H
#define MOZZARELLA_CODECS_WUFFS_H

/**
 * @file codecs/wuffs.h
 * @brief Wuffs-backed image decoders.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a PNG image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded PNG bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_png_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode the first frame of a GIF image into RGBA8 pixels.
 *
 * @details Decodes only the first frame. Transparent pixels are written as
 * zero-valued RGBA bytes.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded GIF bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_gif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode a BMP image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded BMP bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_bmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode a WBMP image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded WBMP bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_wbmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode a NIE image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded NIE bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_nie_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode a TGA image into RGBA8 pixels.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded TGA bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_tga_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

#endif // !MOZZARELLA_CODECS_WUFFS_H
