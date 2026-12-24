/***********************************/

#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/compositor.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Validate compositor, frame, and output arguments.
 *
 * @details Zeros @p out_pixels before checking the frame and validates disposal
 * and blend modes.
 *
 * @param comp The compositor to check.
 * @param frame The frame to validate.
 * @param out_pixels Receives null before validation.
 * @param err Optional error string, or null.
 *
 * @return True when the arguments are valid, false otherwise.
 */
static b32 compositor_args_ok(const mozzarella_compositor_t *comp,
                              const mozzarella_raw_frame_t *frame,
                              const u8 **out_pixels, string *err) {
  if (!comp || !comp->canvas || comp->width == 0 || comp->height == 0) {
    mozzarella_error_set(err, "compositor is not initialized");
    return false;
  }

  if (!out_pixels) {
    mozzarella_error_set(err, "compositor output is null");
    return false;
  }

  *out_pixels = null;

  if (!frame || !frame->pixels) {
    mozzarella_error_set(err, "animation frame is invalid");
    return false;
  }

  if (frame->width == 0 || frame->height == 0) {
    mozzarella_error_set(err, "animation frame has zero dimensions");
    return false;
  }

  if ((u64)frame->x + (u64)frame->width > (u64)comp->width ||
      (u64)frame->y + (u64)frame->height > (u64)comp->height) {
    mozzarella_error_set(err, "animation frame exceeds canvas");
    return false;
  }

  if (frame->delay_den == 0) {
    mozzarella_error_set(err, "animation frame delay denominator is zero");
    return false;
  }

  if (frame->disposal != MOZZARELLA_DISPOSAL_NONE &&
      frame->disposal != MOZZARELLA_DISPOSAL_BACKGROUND &&
      frame->disposal != MOZZARELLA_DISPOSAL_PREVIOUS) {
    mozzarella_error_set(err, "animation frame disposal is invalid");
    return false;
  }

  if (frame->blend != MOZZARELLA_BLEND_SOURCE &&
      frame->blend != MOZZARELLA_BLEND_OVER) {
    mozzarella_error_set(err, "animation frame blend is invalid");
    return false;
  }

  return true;
}

//
//
//

/**
 * @brief Clear a canvas rectangle to transparent black.
 *
 * @param canvas The RGBA8 canvas pixels.
 * @param canvas_width Canvas width in pixels.
 * @param x Rectangle left coordinate.
 * @param y Rectangle top coordinate.
 * @param width Rectangle width in pixels.
 * @param height Rectangle height in pixels.
 */
static void clear_rect(u8 *canvas, u32 canvas_width, u32 x, u32 y, u32 width,
                       u32 height) {
  u64 row_bytes = (u64)width * 4u;
  for (u32 row = 0; row < height; row++) {
    u64 offset = ((u64)(y + row) * (u64)canvas_width + (u64)x) * 4u;
    memset(canvas + offset, 0, (size_t)row_bytes);
  }
}

//
//
//

/**
 * @brief Blend a straight RGBA8 source pixel over a destination pixel.
 *
 * @details Uses straight RGBA8 compositing, ignores transparent sources, and
 * rounds channels to the nearest value.
 *
 * @param dst Destination pixel, updated in place.
 * @param src Source pixel.
 */
static void blend_over_pixel(u8 *dst, const u8 *src) {
  u32 sa = src[3];
  if (sa == 0)
    return;

  if (sa == 255) {
    memcpy(dst, src, 4);
    return;
  }

  u32 da = dst[3];
  if (da == 0) {
    memcpy(dst, src, 4);
    return;
  }

  u32 out_a = sa + (da * (255u - sa) + 127u) / 255u;
  u64 den = (u64)out_a * 255u;
  for (u32 channel = 0; channel < 3; channel++) {
    u64 num =
        (u64)src[channel] * sa * 255u + (u64)dst[channel] * da * (255u - sa);
    dst[channel] = (u8)((num + den / 2u) / den);
  }

  dst[3] = (u8)out_a;
}

//
//
//

b32 mozzarella_compositor_init(arena_t *arena, u32 width, u32 height,
                               mozzarella_compositor_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "compositor output is null");
    return false;
  }

  *out = (mozzarella_compositor_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  mozzarella_image_t image = {0};
  if (!mozzarella_image_prepare(arena, width, height, &image, err))
    return false;

  u64 bytes = (u64)width * (u64)height * 4u;
  memset(image.pixels, 0, (size_t)bytes);

  out->arena = arena;
  out->width = width;
  out->height = height;
  out->canvas = image.pixels;
  return true;
}

b32 mozzarella_compositor_draw(mozzarella_compositor_t *comp,
                               const mozzarella_raw_frame_t *frame,
                               const u8 **out_pixels, string *err) {
  if (!compositor_args_ok(comp, frame, out_pixels, err))
    return false;

  u64 canvas_bytes = (u64)comp->width * (u64)comp->height * 4u;
  if (comp->has_disposal) {
    if (comp->disposal == MOZZARELLA_DISPOSAL_BACKGROUND)
      clear_rect(comp->canvas, comp->width, comp->disposal_x, comp->disposal_y,
                 comp->disposal_width, comp->disposal_height);
    else if (comp->disposal == MOZZARELLA_DISPOSAL_PREVIOUS) {
      if (!comp->has_previous) {
        mozzarella_error_set(err, "animation previous frame is missing");
        return false;
      }

      memcpy(comp->canvas, comp->previous, (size_t)canvas_bytes);
      comp->has_previous = false;
    }

    comp->has_disposal = false;
  }

  if (frame->disposal == MOZZARELLA_DISPOSAL_PREVIOUS) {
    if (!comp->previous)
      comp->previous = arena_alloc(comp->arena, u8, canvas_bytes);

    memcpy(comp->previous, comp->canvas, (size_t)canvas_bytes);
    comp->has_previous = true;
  }

  u64 canvas_stride = (u64)comp->width * 4u;
  u64 frame_stride = (u64)frame->width * 4u;
  for (u32 row = 0; row < frame->height; row++) {
    const u8 *src = frame->pixels + (u64)row * frame_stride;
    u8 *dst = comp->canvas + ((u64)(frame->y + row) * canvas_stride) +
              (u64)frame->x * 4u;

    if (frame->blend == MOZZARELLA_BLEND_SOURCE)
      memcpy(dst, src, (size_t)frame_stride);
    else
      for (u32 column = 0; column < frame->width; column++)
        blend_over_pixel(dst + (u64)column * 4u, src + (u64)column * 4u);
  }

  comp->has_disposal = true;
  comp->disposal = frame->disposal;
  comp->disposal_x = frame->x;
  comp->disposal_y = frame->y;
  comp->disposal_width = frame->width;
  comp->disposal_height = frame->height;

  *out_pixels = comp->canvas;
  return true;
}
