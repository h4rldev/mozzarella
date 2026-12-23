#ifndef MOZZARELLA_TYPES_H
#define MOZZARELLA_TYPES_H

/**
 * @file types.h
 * @brief Unified header for mozzarella's types.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief A decoded RGBA8 image.
 */
typedef struct mozzarella_image {
  u8 *pixels; /**< RGBA8, non-premultiplied, row-major, top-left origin. */
  u32 width;  /**< Width in pixels, nonzero. */
  u32 height; /**< Height in pixels, nonzero. */
} mozzarella_image_t;

//
//
//

/**
 * @brief Decode function signature for one codec backend.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded image bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
typedef b32 (*mozzarella_codec_decode_fn)(arena_t *arena, const u8 *bytes,
                                          u64 size, mozzarella_image_t *out,
                                          string *err);

//
//
//

/**
 * @brief Descriptor returned by the sniffer.
 */
typedef struct mozzarella_codec {
  const cstr *name; /**< Static format name, such as `"png"`. */
  mozzarella_codec_decode_fn decode; /**< Decode entry point. */
} mozzarella_codec_t;

#endif // !MOZZARELLA_TYPES_H
