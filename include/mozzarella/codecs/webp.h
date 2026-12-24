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

//
//
//

/**
 * @brief Decode one complete animated WebP cycle into batched RGBA8 frames.
 *
 * @details Every emitted frame is a composited full-canvas RGBA8 image.
 * Frame pixels are copied into batch storage owned by @p arena and are only
 * valid for the duration of the callback. Static WebPs yield one frame.
 *
 * @param arena The arena owning temporary decode and batch storage.
 * @param bytes The encoded WebP bytes.
 * @param size The size of @p bytes in bytes.
 * @param batch_size Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES.
 * @param on_batch Callback receiving each batch.
 * @param context Caller context passed to @p on_batch.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid input, limits, or callback abort.
 */
b32 mozzarella_codec_webp_animate(arena_t *arena, const u8 *bytes, u64 size,
                                  u32 batch_size, mozzarella_batch_fn on_batch,
                                  void *context, string *err);

//
//
//

/**
 * @brief Probe a WebP header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_webp_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_WEBP_H
