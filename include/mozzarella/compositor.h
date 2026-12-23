#ifndef MOZZARELLA_COMPOSITOR_H
#define MOZZARELLA_COMPOSITOR_H

/**
 * @file compositor.h
 * @brief Internal full-canvas animation compositor.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/** How a frame rect is treated before the next frame is drawn. */
typedef enum mozzarella_disposal {
  MOZZARELLA_DISPOSAL_NONE = 0,
  MOZZARELLA_DISPOSAL_BACKGROUND = 1,
  MOZZARELLA_DISPOSAL_PREVIOUS = 2,
} mozzarella_disposal_t;

/** How a raw frame rect combines with the destination canvas. */
typedef enum mozzarella_blend {
  MOZZARELLA_BLEND_SOURCE = 0,
  MOZZARELLA_BLEND_OVER = 1,
} mozzarella_blend_t;

/**
 * @brief One codec-decoded frame rectangle before canvas composition.
 */
typedef struct mozzarella_raw_frame {
  const u8 *pixels; /**< RGBA8 pixels for @ref width by @ref height. */
  u32 x;            /**< Left edge on the canvas. */
  u32 y;            /**< Top edge on the canvas. */
  u32 width;        /**< Frame width in pixels. */
  u32 height;       /**< Frame height in pixels. */
  u32 delay_num;    /**< Delay numerator. */
  u32 delay_den;    /**< Delay denominator, nonzero. */
  mozzarella_disposal_t disposal; /**< Disposal after display. */
  mozzarella_blend_t blend;       /**< Blend rule for this frame. */
} mozzarella_raw_frame_t;

/**
 * @brief Reusable full-canvas compositor.
 */
typedef struct mozzarella_compositor {
  arena_t *arena;   /**< Arena owning canvas and previous buffers. */
  u32 width;        /**< Canvas width in pixels. */
  u32 height;       /**< Canvas height in pixels. */
  u8 *canvas;       /**< Current full-canvas RGBA8 pixels. */
  u8 *previous;     /**< Saved canvas for previous disposal, or null. */
  b32 has_previous; /**< True when @ref previous holds a snapshot. */
  b32 has_disposal; /**< True when a pending disposal must run first. */
  mozzarella_disposal_t disposal; /**< Pending disposal rule. */
  u32 disposal_x;                 /**< Pending disposal x. */
  u32 disposal_y;                 /**< Pending disposal y. */
  u32 disposal_width;             /**< Pending disposal width. */
  u32 disposal_height;            /**< Pending disposal height. */
} mozzarella_compositor_t;

//
//
//

/**
 * @brief Initialize a transparent full-canvas compositor.
 *
 * @param arena The arena owning canvas storage.
 * @param width The canvas width in pixels.
 * @param height The canvas height in pixels.
 * @param out Receives the initialized compositor, or a zeroed value on error.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid arguments or dimensions.
 */
b32 mozzarella_compositor_init(arena_t *arena, u32 width, u32 height,
                               mozzarella_compositor_t *out, string *err);

/**
 * @brief Composite one raw frame and return the current full canvas.
 *
 * @details Applies the previous frame's pending disposal first. Snapshots the
 * canvas before drawing when this frame requests previous disposal. Background
 * disposal clears the frame rect to transparent black.
 *
 * @param comp The initialized compositor.
 * @param frame The raw frame to draw.
 * @param out_pixels Receives the borrowed full-canvas RGBA8 pixels.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid frame or bounds.
 */
b32 mozzarella_compositor_draw(mozzarella_compositor_t *comp,
                               const mozzarella_raw_frame_t *frame,
                               const u8 **out_pixels, string *err);

#endif // !MOZZARELLA_COMPOSITOR_H
