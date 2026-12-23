#ifndef MOZZARELLA_BATCH_H
#define MOZZARELLA_BATCH_H

/**
 * @file batch.h
 * @brief Internal animation frame batching driver.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Batch accumulator and callback state.
 */
typedef struct mozzarella_frame_batch {
  mozzarella_animation_info_t info; /**< Shared animation metadata. */
  mozzarella_batch_fn on_batch;     /**< Callback to invoke. */
  void *context;                    /**< Callback context. */
  mozzarella_frame_t *frames;       /**< Batch descriptor array. */
  u8 *pixels;                       /**< Copied batch pixel storage. */
  u32 batch_size;                   /**< Maximum frames per callback. */
  u32 count;                        /**< Frames in the current batch. */
  u32 emitted;                      /**< Frames pushed so far. */
  u64 frame_bytes;                  /**< RGBA8 bytes per full canvas. */
} mozzarella_frame_batch_t;

//
//
//

/**
 * @brief Initialize batch storage and validate the batch pixel budget.
 *
 * @details Rejects zero dimensions, a zero frame count, a null callback,
 * @p batch_size outside 1 to @ref MOZZARELLA_MAX_BATCH_FRAMES, and
 * `width * height * batch_size` over @ref MOZZARELLA_MAX_PIXELS.
 *
 * @param arena The arena owning batch storage.
 * @param info The animation metadata shared with every callback.
 * @param batch_size Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES.
 * @param on_batch The callback to invoke per batch.
 * @param context Caller context passed to @p on_batch.
 * @param out Receives the initialized batch state, or a zeroed value on error.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid arguments or over-cap pixels.
 */
b32 mozzarella_frame_batch_init(arena_t *arena,
                                const mozzarella_animation_info_t *info,
                                u32 batch_size, mozzarella_batch_fn on_batch,
                                void *context, mozzarella_frame_batch_t *out,
                                string *err);

/**
 * @brief Copy one composited frame into the current batch.
 *
 * @details Calls @ref mozzarella_batch_fn when the batch fills. A callback
 * false return aborts and propagates its error, or sets a generic abort error
 * when the callback left @p err unchanged.
 *
 * @param batch The initialized batch state.
 * @param pixels Borrowed full-canvas RGBA8 pixels to copy.
 * @param delay_num The frame delay numerator.
 * @param delay_den The frame delay denominator, nonzero.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid input, overflow, or abort.
 */
b32 mozzarella_frame_batch_push(mozzarella_frame_batch_t *batch,
                                const u8 *pixels, u32 delay_num, u32 delay_den,
                                string *err);

/**
 * @brief Verify all frames were pushed and flush the final partial batch.
 *
 * @param batch The initialized batch state.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on count mismatch or callback abort.
 */
b32 mozzarella_frame_batch_finish(mozzarella_frame_batch_t *batch, string *err);

#endif // !MOZZARELLA_BATCH_H
