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
 * @brief Decode one complete APNG animation cycle into batched RGBA8 frames.
 *
 * @details Every emitted frame is a composited full-canvas RGBA8 image.
 * Frame pixels are copied into batch storage owned by @p arena and are only
 * valid for the duration of the callback. Static PNGs yield one frame.
 *
 * @param arena The arena owning temporary decode and batch storage.
 * @param bytes The encoded PNG or APNG bytes.
 * @param size The size of @p bytes in bytes.
 * @param batch_size Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES.
 * @param on_batch Callback receiving each batch.
 * @param context Caller context passed to @p on_batch.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid input, limits, or callback abort.
 */
b32 mozzarella_codec_png_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err);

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
 * @brief Decode one complete GIF animation cycle into batched RGBA8 frames.
 *
 * @details Every emitted frame is a composited full-canvas RGBA8 image.
 * Frame pixels are copied into batch storage owned by @p arena and are only
 * valid for the duration of the callback.
 *
 * @param arena The arena owning temporary decode and batch storage.
 * @param bytes The encoded GIF bytes.
 * @param size The size of @p bytes in bytes.
 * @param batch_size Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES.
 * @param on_batch Callback receiving each batch.
 * @param context Caller context passed to @p on_batch.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid input, limits, or callback abort.
 */
b32 mozzarella_codec_gif_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err);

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

//
//
//

/**
 * @brief Probe a PNG or APNG header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_png_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief Probe a GIF header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_gif_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief Probe a BMP header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_bmp_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief Probe a WBMP header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_wbmp_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief Probe a NIE header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_nie_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief Probe a TGA header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_tga_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_WUFFS_H
