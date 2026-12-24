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
 * @brief Header-only image metadata returned by @ref mozzarella_probe.
 */
typedef struct mozzarella_metadata {
  const cstr *codec; /**< Static format name, or null on failure. */
  u32 width;         /**< Image or canvas width in pixels, nonzero. */
  u32 height;        /**< Image or canvas height in pixels, nonzero. */
  u32 frame_count;   /**< Frames in one cycle, nonzero. */
  u32 loop_count;    /**< Total cycles; 0 means infinite. */
  u8 orientation;    /**< EXIF-style orientation 1 through 8, or 0. */
} mozzarella_metadata_t;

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

//
//
//

/** Maximum number of frames delivered in one callback batch. */
#define MOZZARELLA_MAX_BATCH_FRAMES 16u

//
//
//

/**
 * @brief Animation metadata shared by all batches of one call.
 */
typedef struct mozzarella_animation_info {
  u32 width;       /**< Canvas width in pixels, nonzero. */
  u32 height;      /**< Canvas height in pixels, nonzero. */
  u32 frame_count; /**< Total frames in one cycle, nonzero. */
  u32 loop_count;  /**< Total cycles; 0 means infinite. */
} mozzarella_animation_info_t;

//
//
//

/**
 * @brief One composited frame in a callback batch.
 */
typedef struct mozzarella_frame {
  const u8 *pixels; /**< Borrowed full-canvas RGBA8 pixels. */
  u32 delay_num;    /**< Frame delay numerator. */
  u32 delay_den;    /**< Frame delay denominator, nonzero. */
} mozzarella_frame_t;

//
//
//

/**
 * @brief Receive one batch of decoded animation frames.
 *
 * @details Frames are in playback order and their pixels remain valid only
 * for the duration of the callback. Returning false aborts decoding; any
 * error set through @p err is preserved by @ref mozzarella_decode_animation.
 *
 * @param context Caller-supplied context.
 * @param info Decoded animation metadata.
 * @param frames Contiguous frames, valid only during the callback.
 * @param frame_count Number of frames in @p frames, nonzero.
 * @param err Optional error string, or null.
 *
 * @return True to continue, false to abort.
 */
typedef b32 (*mozzarella_batch_fn)(void *context,
                                   const mozzarella_animation_info_t *info,
                                   const mozzarella_frame_t *frames,
                                   u32 frame_count, string *err);

//
//
//

/** Payload encoding of one ICO or CUR directory entry. */
typedef enum mozzarella_ico_format {
  MOZZARELLA_ICO_FORMAT_BMP = 0, /**< BMP or DIB payload. */
  MOZZARELLA_ICO_FORMAT_PNG = 1, /**< PNG payload. */
} mozzarella_ico_format_t;

//
//
//

/**
 * @brief Metadata for one ICO or CUR directory entry.
 */
typedef struct mozzarella_ico_entry {
  u32 width;                      /**< Width in pixels, 1 through 256. */
  u32 height;                     /**< Height in pixels, 1 through 256. */
  mozzarella_ico_format_t format; /**< Payload encoding. */
} mozzarella_ico_entry_t;

#endif // !MOZZARELLA_TYPES_H
