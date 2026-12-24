/***********************************/

#include <stdlib.h>
#include <string.h>

#include <wuffs/wuffs-v0.3.c>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/batch.h>
#include <mozzarella/codecs/wuffs.h>
#include <mozzarella/compositor.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

typedef wuffs_base__image_decoder *(*wuffs_alloc_decoder_fn)(void);

//
//
//

typedef struct png_fctl_cursor {
  const u8 *bytes;
  u64 size;
  u64 offset;
  b32 has_actl;
} png_fctl_cursor_t;

//
//
//

/**
 * @brief Translate a Wuffs status into an error message.
 *
 * @param err Optional error string, or null.
 * @param status The Wuffs status to describe.
 */
static void wuffs_status_error(string *err, wuffs_base__status status) {
  const cstr *message = wuffs_base__status__message(&status);
  mozzarella_error_set(err, message ? message : "invalid image data");
}

//
//
//

/**
 * @brief Allocate a Wuffs GIF image decoder.
 *
 * @return The decoder as a base image decoder, or null.
 */
static wuffs_base__image_decoder *wuffs_gif_alloc_decoder(void) {
  return wuffs_gif__decoder__alloc_as__wuffs_base__image_decoder();
}

//
//
//

/**
 * @brief Allocate a Wuffs PNG image decoder.
 *
 * @return The decoder as a base image decoder, or null.
 */
static wuffs_base__image_decoder *wuffs_png_alloc_decoder(void) {
  return wuffs_png__decoder__alloc_as__wuffs_base__image_decoder();
}

//
//
//

/**
 * @brief Read a big-endian 32-bit integer.
 *
 * @param p The four input bytes.
 *
 * @return The decoded value.
 */
static u32 png_be32(const u8 *p) {
  return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

//
//
//

/**
 * @brief Scan PNG chunks for the next fcTL frame control chunk.
 *
 * @details Records acTL presence and stops at IEND; a zero fcTL denominator is
 * replaced with 100.
 *
 * @param cursor The chunk cursor, advanced past the scanned chunks.
 * @param found Receives whether an fcTL chunk was found.
 * @param num Receives the frame delay numerator.
 * @param den Receives the frame delay denominator.
 * @param err Optional error string, or null.
 *
 * @return True on a valid scan, false on malformed chunk data.
 */
static b32 png_next_fctl(png_fctl_cursor_t *cursor, b32 *found, u32 *num,
                         u32 *den, string *err) {
  *found = false;
  while (cursor->offset <= cursor->size &&
         cursor->size - cursor->offset >= 12u) {
    const u8 *p = cursor->bytes + cursor->offset;
    u32 len = png_be32(p);
    if ((u64)len > cursor->size - cursor->offset - 12u) {
      mozzarella_error_set(err, "truncated PNG chunk");
      return false;
    }

    u64 next = cursor->offset + 12u + (u64)len;
    if (memcmp(p + 4, "IEND", 4) == 0)
      return true;
    if (memcmp(p + 4, "acTL", 4) == 0)
      cursor->has_actl = true;
    if (memcmp(p + 4, "fcTL", 4) == 0) {
      if (len != 26) {
        mozzarella_error_set(err, "invalid PNG fcTL chunk");
        return false;
      }

      *num = ((u32)p[28] << 8) | p[29];
      *den = ((u32)p[30] << 8) | p[31];
      if (*den == 0)
        *den = 100;

      cursor->offset = next;
      *found = true;
      return true;
    }

    cursor->offset = next;
  }

  return true;
}

//
//
//

/**
 * @brief Extract and decompress an ICC profile from a PNG iCCP chunk.
 *
 * @details The returned pointer lives in @p scratch_out and must be freed by
 * freeing that arena.
 *
 * @param bytes The PNG bytes.
 * @param size The size of @p bytes in bytes.
 * @param scratch_out Receives the arena owning the result, or null.
 * @param profile_size_out Receives the profile size in bytes.
 *
 * @return The profile bytes, or null when absent or malformed.
 */
static u8 *png_icc_extract(const u8 *bytes, u64 size, arena_t **scratch_out,
                           u64 *profile_size_out) {
  *scratch_out = null;
  *profile_size_out = 0;

  u64 pos = 8u;
  while (pos <= size && size - pos >= 12u) {
    const u8 *chunk = bytes + pos;
    u32 len = png_be32(chunk);
    if ((u64)len > size - pos - 12u)
      return null;

    if (memcmp(chunk + 4, "iCCP", 4) == 0) {
      const u8 *data = chunk + 8u;
      u64 name_len = 0;
      while (name_len < len && name_len < 80u && data[name_len] != 0)
        name_len++;
      if (name_len == 0 || name_len >= 80u || name_len >= len ||
          data[name_len] != 0 || (u64)len - name_len < 2u ||
          data[name_len + 1u] != 0)
        return null;

      const u8 *compressed = data + name_len + 2u;
      u64 compressed_size = (u64)len - name_len - 2u;
      arena_t *scratch = arena_new(MOZZARELLA_ICC_MAX_BYTES + KiB(4), KiB(4));
      u8 *profile = arena_alloc(scratch, u8, MOZZARELLA_ICC_MAX_BYTES);

      wuffs_zlib__decoder *decoder = wuffs_zlib__decoder__alloc();
      if (!decoder) {
        arena_free(scratch);
        return null;
      }

      wuffs_base__io_buffer src = wuffs_base__ptr_u8__reader(
          (uint8_t *)compressed, (size_t)compressed_size, true);
      wuffs_base__io_buffer dst =
          wuffs_base__ptr_u8__writer(profile, (size_t)MOZZARELLA_ICC_MAX_BYTES);
      u8 workbuf_byte = 0;
      wuffs_base__status status = wuffs_zlib__decoder__transform_io(
          decoder, &dst, &src, wuffs_base__make_slice_u8(&workbuf_byte, 1u));
      free(decoder);

      if (status.repr || dst.meta.wi == 0) {
        arena_free(scratch);
        return null;
      }

      *scratch_out = scratch;
      *profile_size_out = (u64)dst.meta.wi;
      return profile;
    }

    if (memcmp(chunk + 4, "IEND", 4) == 0)
      return null;

    pos += 12u + (u64)len;
  }

  return null;
}

//
//
//

/**
 * @brief Validate common Wuffs still-image decoder arguments.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives a zeroed image on entry.
 * @param err Optional error string, or null.
 *
 * @return True when the arguments are valid.
 */
static b32 wuffs_args_ok(arena_t *arena, const u8 *bytes, u64 size,
                         mozzarella_image_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  *out = (mozzarella_image_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  return true;
}

//
//
//

/**
 * @brief Decode one image with a Wuffs decoder into RGBA8.
 *
 * @details Uses a temporary arena for the decoder work buffer and releases it
 * before returning.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image.
 * @param err Optional error string, or null.
 * @param decoder The allocated Wuffs decoder.
 *
 * @return True on success, false on invalid or truncated input.
 */
static b32 wuffs_decode(arena_t *arena, const u8 *bytes, u64 size,
                        mozzarella_image_t *out, string *err,
                        wuffs_base__image_decoder *decoder) {
  arena_t *scratch = null;
  b32 ok = false;

  wuffs_base__io_buffer src =
      wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__image_config config = wuffs_base__null_image_config();
  wuffs_base__status status =
      wuffs_base__image_decoder__decode_image_config(decoder, &config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  u32 width = wuffs_base__pixel_config__width(&config.pixcfg);
  u32 height = wuffs_base__pixel_config__height(&config.pixcfg);
  if (!mozzarella_image_prepare(arena, width, height, out, err))
    goto cleanup;

  wuffs_base__range_ii_u64 workbuf_len =
      wuffs_base__image_decoder__workbuf_len(decoder);
  if (workbuf_len.min_incl > workbuf_len.max_incl ||
      workbuf_len.min_incl > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "invalid work buffer size");
    goto cleanup;
  }

  wuffs_base__slice_u8 workbuf = wuffs_base__make_slice_u8(null, 0);
  if (workbuf_len.min_incl > 0) {
    scratch = arena_new(workbuf_len.min_incl + (u64)KiB(4), (u64)KiB(4));
    u8 *workbuf_bytes = arena_alloc(scratch, u8, workbuf_len.min_incl);
    workbuf =
        wuffs_base__make_slice_u8(workbuf_bytes, (size_t)workbuf_len.min_incl);
  }

  wuffs_base__pixel_config__set(
      &config.pixcfg, WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL,
      WUFFS_BASE__PIXEL_SUBSAMPLING__NONE, width, height);

  u64 pixel_bytes = (u64)width * (u64)height * 4u;
  wuffs_base__pixel_buffer pixels = wuffs_base__null_pixel_buffer();
  status = wuffs_base__pixel_buffer__set_from_slice(
      &pixels, &config.pixcfg,
      wuffs_base__make_slice_u8(out->pixels, (size_t)pixel_bytes));
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  wuffs_base__frame_config frame_config = wuffs_base__null_frame_config();
  status = wuffs_base__image_decoder__decode_frame_config(decoder,
                                                          &frame_config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  status = wuffs_base__image_decoder__decode_frame(
      decoder, &pixels, &src, WUFFS_BASE__PIXEL_BLEND__SRC, workbuf, null);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  ok = true;

cleanup:
  if (scratch)
    arena_free(scratch);

  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

//
//
//

/**
 * @brief Validate and return a frame rectangle within the canvas.
 *
 * @details Returns false for empty or out-of-canvas frame rectangles.
 *
 * @param frame The decoded frame configuration.
 * @param canvas_width Canvas width in pixels.
 * @param canvas_height Canvas height in pixels.
 * @param x Receives the frame left coordinate.
 * @param y Receives the frame top coordinate.
 * @param width Receives the frame width.
 * @param height Receives the frame height.
 *
 * @return True when the rectangle is non-empty and within the canvas.
 */
static b32 wuffs_frame_bounds(const wuffs_base__frame_config *frame,
                              u32 canvas_width, u32 canvas_height, u32 *x,
                              u32 *y, u32 *width, u32 *height) {
  wuffs_base__rect_ie_u32 bounds = wuffs_base__frame_config__bounds(frame);
  *x = bounds.min_incl_x;
  *y = bounds.min_incl_y;
  *width = wuffs_base__frame_config__width(frame);
  *height = wuffs_base__frame_config__height(frame);

  return *width != 0u && *height != 0u && *x <= canvas_width &&
         *y <= canvas_height && *width <= canvas_width - *x &&
         *height <= canvas_height - *y;
}

//
//
//

/**
 * @brief Decode one GIF or APNG animation cycle through the shared pipeline.
 *
 * @details Reads PNG frame delays from fcTL chunks, derives GIF delays from
 * frame durations, and applies embedded ICC profiles to decoded frames.
 *
 * @param arena The arena that owns returned and scratch storage.
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param batch_size Frames per callback batch.
 * @param on_batch Batch callback.
 * @param context Caller context passed to @p on_batch.
 * @param err Optional error string, or null.
 * @param alloc Decoder allocation function.
 * @param is_png Whether the input is APNG.
 *
 * @return True when every frame was delivered, false on failure or abort.
 */
static b32 wuffs_animate(arena_t *arena, const u8 *bytes, u64 size,
                         u32 batch_size, mozzarella_batch_fn on_batch,
                         void *context, string *err,
                         wuffs_alloc_decoder_fn alloc, b32 is_png) {
  u32 width = 0;
  u32 height = 0;
  u32 frame_count = 0;
  u64 max_frame_bytes = 0;
  mozzarella_compositor_t comp = {0};
  wuffs_base__image_decoder *decoder = alloc();
  arena_t *icc_scratch = null;
  u8 *icc_profile = null;
  u64 icc_profile_size = 0;
  b32 ok = false;

  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  wuffs_base__io_buffer src =
      wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__image_config config = wuffs_base__null_image_config();
  wuffs_base__status status =
      wuffs_base__image_decoder__decode_image_config(decoder, &config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  width = wuffs_base__pixel_config__width(&config.pixcfg);
  height = wuffs_base__pixel_config__height(&config.pixcfg);
  if (!mozzarella_compositor_init(arena, width, height, &comp, err))
    goto cleanup;

  for (;;) {
    wuffs_base__frame_config frame = wuffs_base__null_frame_config();
    status =
        wuffs_base__image_decoder__decode_frame_config(decoder, &frame, &src);
    if (status.repr == wuffs_base__note__end_of_data)
      break;
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    u32 frame_x = 0;
    u32 frame_y = 0;
    u32 frame_w = 0;
    u32 frame_h = 0;
    if (!wuffs_frame_bounds(&frame, width, height, &frame_x, &frame_y, &frame_w,
                            &frame_h)) {
      mozzarella_error_set(err, "animation frame exceeds canvas");
      goto cleanup;
    }

    u64 frame_bytes = (u64)frame_w * (u64)frame_h * 4u;
    if (frame_count == UINT32_MAX) {
      mozzarella_error_set(err, "animation has too many frames");
      goto cleanup;
    }

    frame_count++;
    if (frame_bytes > max_frame_bytes)
      max_frame_bytes = frame_bytes;
  }

  if (frame_count == 0) {
    mozzarella_error_set(err, "animation has no frames");
    goto cleanup;
  }

  png_fctl_cursor_t fctl = {bytes, size, 8u, false};
  u32 first_delay_num = 0;
  u32 first_delay_den = 1;
  b32 first_found = false;

  if (is_png) {
    if (!png_next_fctl(&fctl, &first_found, &first_delay_num, &first_delay_den,
                       err))
      goto cleanup;

    if (frame_count > 1 && !first_found) {
      mozzarella_error_set(err, "APNG frame has no fcTL");
      goto cleanup;
    }

    icc_profile = png_icc_extract(bytes, size, &icc_scratch, &icc_profile_size);
  }

  u32 loop_count = wuffs_base__image_decoder__num_animation_loops(decoder);
  if (is_png) {
    if (!fctl.has_actl)
      loop_count = 1u;
  } else if (frame_count == 1)
    loop_count = 1u;

  free(decoder);
  decoder = null;

  mozzarella_frame_batch_t batch = {0};
  mozzarella_animation_info_t info = {width, height, frame_count, loop_count};
  if (!mozzarella_frame_batch_init(arena, &info, batch_size, on_batch, context,
                                   &batch, err))
    goto cleanup;

  u64 canvas_bytes = (u64)width * (u64)height * 4u;
  u8 *decode_pixels = arena_alloc(arena, u8, canvas_bytes);
  u8 *raw_pixels = arena_alloc(arena, u8, max_frame_bytes);

  decoder = alloc();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    goto cleanup;
  }

  src = wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__pixel_config pixcfg = wuffs_base__null_pixel_config();
  wuffs_base__pixel_config__set(
      &pixcfg, WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL,
      WUFFS_BASE__PIXEL_SUBSAMPLING__NONE, width, height);
  wuffs_base__pixel_buffer pixels = wuffs_base__null_pixel_buffer();
  status = wuffs_base__pixel_buffer__set_from_slice(
      &pixels, &pixcfg,
      wuffs_base__make_slice_u8(decode_pixels, (size_t)canvas_bytes));
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  wuffs_base__slice_u8 workbuf = wuffs_base__empty_slice_u8();
  for (u32 i = 0; i < frame_count; i++) {
    wuffs_base__frame_config frame = wuffs_base__null_frame_config();
    status =
        wuffs_base__image_decoder__decode_frame_config(decoder, &frame, &src);
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    if (i == 0) {
      wuffs_base__range_ii_u64 workbuf_len =
          wuffs_base__image_decoder__workbuf_len(decoder);
      if (workbuf_len.min_incl > workbuf_len.max_incl ||
          workbuf_len.min_incl > (u64)SIZE_MAX) {
        mozzarella_error_set(err, "invalid work buffer size");
        goto cleanup;
      }

      if (workbuf_len.min_incl > 0) {
        u8 *workbuf_bytes = arena_alloc(arena, u8, workbuf_len.min_incl);
        workbuf = wuffs_base__make_slice_u8(workbuf_bytes,
                                            (size_t)workbuf_len.min_incl);
      }
    }

    u32 x = 0;
    u32 y = 0;
    u32 fw = 0;
    u32 fh = 0;
    if (!wuffs_frame_bounds(&frame, width, height, &x, &y, &fw, &fh)) {
      mozzarella_error_set(err, "animation frame exceeds canvas");
      goto cleanup;
    }

    status = wuffs_base__image_decoder__decode_frame(
        decoder, &pixels, &src, WUFFS_BASE__PIXEL_BLEND__SRC, workbuf, null);
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    u64 row_bytes = (u64)fw * 4u;
    for (u32 row = 0; row < fh; row++) {
      const u8 *src_row = decode_pixels + (((u64)(y + row) * width + x) * 4u);
      memcpy(raw_pixels + (u64)row * row_bytes, src_row, (size_t)row_bytes);
    }

    if (icc_profile) {
      mozzarella_image_t frame_image = {
          .pixels = raw_pixels,
          .width = fw,
          .height = fh,
      };

      (void)mozzarella_icc_apply(&frame_image, icc_profile, icc_profile_size,
                                 null);
    }

    u32 delay_num = 0;
    u32 delay_den = 1;
    if (is_png) {
      if (i == 0) {
        delay_num = first_delay_num;
        delay_den = first_delay_den;
      } else {
        b32 found = false;
        if (!png_next_fctl(&fctl, &found, &delay_num, &delay_den, err))
          goto cleanup;

        if (!found) {
          mozzarella_error_set(err, "APNG frame has no fcTL");
          goto cleanup;
        }
      }
    } else if (frame_count > 1) {
      delay_num = (u32)(wuffs_base__frame_config__duration(&frame) / 7056000u);
      delay_den = 100;
    }

    b32 source_blend =
        is_png
            ? (wuffs_base__frame_config__overwrite_instead_of_blend(&frame) ||
               wuffs_base__frame_config__opaque_within_bounds(&frame))
            : wuffs_base__frame_config__opaque_within_bounds(&frame);
    mozzarella_raw_frame_t raw = {
        .pixels = raw_pixels,
        .x = x,
        .y = y,
        .width = fw,
        .height = fh,
        .delay_num = delay_num,
        .delay_den = delay_den,
        .disposal =
            (mozzarella_disposal_t)wuffs_base__frame_config__disposal(&frame),
        .blend = source_blend ? MOZZARELLA_BLEND_SOURCE : MOZZARELLA_BLEND_OVER,
    };

    const u8 *canvas_pixels = null;
    if (!mozzarella_compositor_draw(&comp, &raw, &canvas_pixels, err))
      goto cleanup;
    if (!mozzarella_frame_batch_push(&batch, canvas_pixels, delay_num,
                                     delay_den, err))
      goto cleanup;
  }

  if (!mozzarella_frame_batch_finish(&batch, err))
    goto cleanup;

  ok = true;

cleanup:
  if (icc_scratch)
    arena_free(icc_scratch);

  free(decoder);
  return ok;
}

//
//
//

/**
 * @brief Probe a Wuffs-decoded image for metadata.
 *
 * @details When @p animated is true, counts frame configurations and reads the
 * loop count for multi-frame animations.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata.
 * @param err Optional error string, or null.
 * @param alloc Decoder allocation function.
 * @param animated Whether to scan frame configurations.
 *
 * @return True on success, false on invalid or truncated input.
 */
static b32 wuffs_probe(const u8 *bytes, u64 size, mozzarella_metadata_t *out,
                       string *err, wuffs_alloc_decoder_fn alloc,
                       b32 animated) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  wuffs_base__image_decoder *decoder = alloc();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  wuffs_base__io_buffer src =
      wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__image_config config = wuffs_base__null_image_config();
  wuffs_base__status status =
      wuffs_base__image_decoder__decode_image_config(decoder, &config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  out->width = wuffs_base__pixel_config__width(&config.pixcfg);
  out->height = wuffs_base__pixel_config__height(&config.pixcfg);
  out->frame_count = 1;
  out->loop_count = 1;

  if (animated) {
    u32 frame_count = 0;
    for (;;) {
      wuffs_base__frame_config frame = wuffs_base__null_frame_config();
      status =
          wuffs_base__image_decoder__decode_frame_config(decoder, &frame, &src);
      if (status.repr == wuffs_base__note__end_of_data)
        break;

      if (status.repr) {
        wuffs_status_error(err, status);
        goto cleanup;
      }

      if (frame_count == UINT32_MAX) {
        mozzarella_error_set(err, "animation has too many frames");
        goto cleanup;
      }

      frame_count++;
    }

    if (frame_count == 0) {
      mozzarella_error_set(err, "animation has no frames");
      goto cleanup;
    }

    out->frame_count = frame_count;
    if (frame_count > 1)
      out->loop_count = wuffs_base__image_decoder__num_animation_loops(decoder);
  }

  ok = true;

cleanup:
  free(decoder);
  return ok;
}

//
//
//

b32 mozzarella_codec_png_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_png__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  if (!ok)
    return false;

  arena_t *profile_scratch = null;
  u64 profile_size = 0;
  u8 *profile = png_icc_extract(bytes, size, &profile_scratch, &profile_size);
  if (profile) {
    (void)mozzarella_icc_apply(out, profile, profile_size, null);
    arena_free(profile_scratch);
  }

  return true;
}

b32 mozzarella_codec_png_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err) {
  return wuffs_animate(arena, bytes, size, batch_size, on_batch, context, err,
                       wuffs_png_alloc_decoder, true);
}

b32 mozzarella_codec_gif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_gif__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_gif_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err) {
  return wuffs_animate(arena, bytes, size, batch_size, on_batch, context, err,
                       wuffs_gif_alloc_decoder, false);
}

b32 mozzarella_codec_bmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_bmp__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_wbmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_wbmp__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_nie_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_nie__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_tga_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_tga__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_png_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_png__decoder__alloc_as__wuffs_base__image_decoder,
                     true);
}

b32 mozzarella_codec_gif_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_gif__decoder__alloc_as__wuffs_base__image_decoder,
                     true);
}

b32 mozzarella_codec_bmp_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_bmp__decoder__alloc_as__wuffs_base__image_decoder,
                     false);
}

b32 mozzarella_codec_wbmp_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_wbmp__decoder__alloc_as__wuffs_base__image_decoder,
                     false);
}

b32 mozzarella_codec_nie_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_nie__decoder__alloc_as__wuffs_base__image_decoder,
                     false);
}

b32 mozzarella_codec_tga_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  return wuffs_probe(bytes, size, out, err,
                     wuffs_tga__decoder__alloc_as__wuffs_base__image_decoder,
                     false);
}
